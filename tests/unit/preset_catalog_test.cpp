#include "luma/contracts/preset_catalog.hpp"
#include "luma/simulator/virtual_storage.hpp"
#include <cstdio>
using namespace luma::contracts;
using Cat=PresetCatalog<3>;
using Store=luma::simulator::VirtualStorage<Cat::byte_size>;
using Record=Store::Record;
constexpr auto ok=Status::ok;
#define CHECK(c,n) do {if (!(c)) {std::fprintf(stderr,"assertion %d\n",n);return n;}} while(false)

// Ordinary host storage composition. Not OTA selector or native durability.
auto read(const Store::Medium& medium) noexcept {
    using R=Result<Cat::Bytes>;
    auto s=Store::recover(medium,1);if(!s.ok()) return R::failure(s.status());
    auto bytes=std::span<const std::uint8_t>(medium[s.get()->slot]).subspan(Record::payload_offset,s.get()->metadata.length);
    auto m=Cat::inspect(bytes,300);if(!m.ok()) return R::failure(m.status());
    Cat::Bytes b{};for(std::size_t i=0;i<b.size();++i)b[i]=bytes[i];
    return R::success(std::move(b));
}
int main() {
    auto b=Cat::empty();auto m=Cat::inspect(b,300);CHECK(m.ok() && m.get()->count==0 && m.get()->next_id==1,1);
    CHECK(!Cat::inspect(b,0).ok() && !Cat::inspect(std::span<const std::uint8_t>(b).first(b.size()-1),300).ok(),2);
    ScenePreset p{120,{1,2,3},{EffectId::gradient,1,{0,0,255}}};
    auto e=ScenePresetCodec::encode(p,300);CHECK(e.ok(),3);
    auto v1=*e.get();v1[2]=1;v1[3]=68;
    auto a=Cat::create(b,std::span<const std::uint8_t>(v1).first(68),300);CHECK(a.ok() && *a.get()==1 && b[14]==2,4);
    auto r=Cat::lookup(b,1,300);CHECK(r.ok() && *r.get()==p && !r.get()->patch().power,5);
    auto changed=p;changed.brightness=200;auto e2=ScenePresetCodec::encode(changed,300);CHECK(e2.ok(),6);
    auto a2=Cat::create(b,*e2.get(),300);CHECK(a2.ok() && *a2.get()==2,7);
    auto a3=Cat::create(b,*e.get(),300);CHECK(a3.ok() && *a3.get()==3,8);
    auto full=b;CHECK(Cat::create(b,*e.get(),300).status()==Status::resource_limit && b==full,9);
    CHECK(Cat::erase(b,2,300)==ok && !Cat::lookup(b,2,300).ok(),10);
    auto i=Cat::id_at(b,1,300);CHECK(i.ok() && *i.get()==3 && !Cat::id_at(b,2,300).ok(),11);
    auto a4=Cat::create(b,*e2.get(),300);CHECK(a4.ok() && *a4.get()==4,12);
    CHECK(Cat::replace(b,1,*e2.get(),300)==ok,13);
    auto r2=Cat::lookup(b,1,300);CHECK(r2.ok() && *r2.get()==changed,14);
    auto stable=b;auto invalid=*e.get();invalid[4]=0;
    CHECK(Cat::replace(b,1,invalid,300)==Status::invalid && b==stable,15);
    CHECK(Cat::erase(b,0,300)==Status::invalid && Cat::replace(b,2,*e.get(),300)==Status::invalid && b==stable,16);
    auto dup=b;dup[Cat::header_size+Cat::entry_size]=1;CHECK(!Cat::inspect(dup,300).ok(),17);
    auto bad=b;bad[2]=2;CHECK(Cat::inspect(bad,300).status()==Status::unsupported,18);
    bad=b;bad[3]=255;CHECK(!Cat::inspect(bad,300).ok(),19);
    bad=b;bad[4]=0;CHECK(!Cat::inspect(bad,300).ok(),20);
    bad=b;bad[Cat::header_size+6]=1;CHECK(!Cat::inspect(bad,300).ok(),21);
    auto exhausted=Cat::empty();for(std::size_t j=4;j<8;++j)exhausted[j]=255;
    auto before=exhausted;CHECK(Cat::create(exhausted,*e.get(),300).status()==Status::resource_limit && exhausted==before,22);
    CHECK(Cat::erase(b,4,300)==ok,23);bad=b;bad.back()=1;CHECK(!Cat::inspect(bad,300).ok(),24);
    auto alias=std::span<const std::uint8_t>(b).subspan(Cat::header_size+4,104);
    auto copied=Cat::create(b,alias,300);CHECK(copied.ok() && *copied.get()==5,25);
    auto q=Cat::lookup(b,5,300);CHECK(q.ok() && *q.get()==changed,26);
    // Exercise durable generations for create, replacement and deletion.
    Store::Medium medium{};auto base=Cat::empty();CHECK(Record::encode(medium[0],1,1,base)==ok,27);medium[0][Record::marker_offset]=Record::committed;
    for(unsigned op=0;op<3;++op) {
        auto staged=base;
        if(op==0){auto x=Cat::create(staged,*e.get(),300);CHECK(x.ok() && *x.get()==1,28);}
        if(op==1)CHECK(Cat::replace(staged,1,*e2.get(),300)==ok,29);
        if(op==2)CHECK(Cat::erase(staged,1,300)==ok,30);
        auto selected=Store::recover(medium,1);CHECK(selected.ok(),31);auto slot=selected.get()->slot;
        for(std::size_t cut=0;cut<Store::write_count;++cut) {
            auto trial=medium;CHECK(Store::save(trial,1,staged,cut)==Status::timeout && trial[slot]==medium[slot],32);
            auto old=read(trial);CHECK(old.ok() && *old.get()==base,33);
        }
        auto corrupt=medium;CHECK(Store::save(corrupt,1,staged,Store::write_count,true)==Status::driver_fault,34);
        auto old=read(corrupt);CHECK(old.ok() && *old.get()==base,35);
        CHECK(Store::save(medium,1,staged,Store::write_count)==ok && medium[slot]==corrupt[slot],36);
        auto now=read(medium);CHECK(now.ok() && *now.get()==staged,37);base=staged;
    }
    auto fresh=read(medium);CHECK(fresh.ok(),38);
    auto next=Cat::create(*fresh.get(),*e.get(),300);CHECK(next.ok() && *next.get()==2,39);
    // Exhaust every truncation; mutate each byte of a full valid catalog.
    for(std::size_t n=0;n<stable.size();++n)CHECK(!Cat::inspect(std::span<const std::uint8_t>(stable).first(n),300).ok(),40);
    for(std::size_t j=0;j<stable.size();++j)for(unsigned val=0;val<256;++val) {
        auto fuzz=stable;fuzz[j]=static_cast<std::uint8_t>(val);auto meta=Cat::inspect(fuzz,300);
        if(meta.ok()) for(std::size_t k=0;k<meta.get()->count;++k){auto id=Cat::id_at(fuzz,k,300);CHECK(id.ok(),41);auto value=Cat::lookup(fuzz,*id.get(),300);CHECK(value.ok() && !value.get()->patch().power,42);}
    }
    std::printf("preset catalog: 42 groups, %zu write cuts, %zu truncations, %zu byte substitutions; catalog=%zu medium=%zu\n",3*Store::write_count,stable.size(),256*stable.size(),sizeof(Cat::Bytes),sizeof(Store::Medium));
}
