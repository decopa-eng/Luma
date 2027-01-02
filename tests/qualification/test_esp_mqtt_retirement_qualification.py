#!/usr/bin/env python3
"""Static fixtures only for the isolated MQTT retirement link audit."""
from pathlib import Path
import struct
import sys
import unittest
from types import SimpleNamespace as NS

sys.dont_write_bytecode=True
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/"tools"))
import qualify_esp_mqtt_retirement as q


class QualificationTest(unittest.TestCase):
    def test_layout_record_flags_and_value(self):
        sym=NS(name=q.LAYOUT,size=40,kind=1,binding=1,value=0,section=1)
        sec=NS(name=".rodata.luma_mqtt_retirement_target_layout",kind=1,flags=2,addr=0,offset=0,size=40)
        elf=NS(symbols=[sym],sections=[None,sec])
        # Synthetic fixture values are not target measurements.
        values=(0x4c4d5154,1,48,8,32,8,24,24,4,4)
        raw=struct.pack("<10I",*values)
        self.assertEqual(q.layout_record(raw,elf,False)["mailbox_bytes"],48)
        for i,v in ((0,0),(1,2),(2,0),(3,3),(4,129),(5,3),(6,0),(7,65),(8,8),(9,8)):
            changed=list(values);changed[i]=v
            with self.subTest(i=i),self.assertRaises(q.Rejected):
                q.layout_record(struct.pack("<10I",*changed),elf,False)
        sec.flags=3
        with self.assertRaises(q.Rejected): q.layout_record(raw,elf,False)
        sec.name=".flash.rodata"
        self.assertEqual(q.layout_record(raw,elf,True)["mailbox_bytes"],48)
        for name,flags,kind in ((".dram0.data",3,1),(".flash.rodata",7,1),(".flash.rodata",1,1),(".flash.rodata",3,8)):
            sec.name,sec.flags,sec.kind=name,flags,kind
            with self.subTest(name=name,flags=flags,kind=kind),self.assertRaises(q.Rejected):
                q.layout_record(raw,elf,True)

    def test_source_entry_is_only_address_witness(self):
        entry=(ROOT/q.ENTRY).read_text(encoding="utf-8")
        self.assertIn("auto* volatile probe=&luma_mqtt_retirement_link_probe;",entry)
        self.assertIn("const std::uint32_t* volatile layout=luma_mqtt_retirement_target_layout;",entry)
        self.assertNotIn("luma_mqtt_retirement_link_probe(",entry)
        self.assertNotIn("esp_mqtt_client_",entry)
        probe=(ROOT/q.PROBE).read_text(encoding="utf-8")
        for name in q.APIS: self.assertEqual(probe.count(name+"("),1)
        for name in ("esp_mqtt_client_init","esp_mqtt_client_start","esp_mqtt_client_register_event",
                     "xTaskCreate","vTaskDelete","app_main("):
            self.assertNotIn(name,probe)
        self.assertIn("binding->event!=MQTT_EVENT_ANY",probe)
        self.assertIn("executor.execute_one()",probe)
        self.assertIn("LUMA_MQTT_RETIREMENT_LINK_QUALIFICATION_ONLY", (ROOT/q.PROBE_HEADER).read_text(encoding="utf-8"))

    def test_map_member_rejects_wrong_or_truncated(self):
        sym=NS(name="esp_mqtt_client_stop",value=0x4000,size=32)
        archive,member="esp-idf/esp-mqtt/libesp-mqtt.a","mqtt_client.c.obj"
        row=f"Linker script and memory map\n .text.esp_mqtt_client_stop\n 0x4000 0x20 {archive}({member})\n"
        self.assertEqual(q.map_member(row,sym,archive,member,Path("/tmp/esp32"))["symbol_bytes"],32)
        for bad in (row.replace("0x20","0x1f"),row.replace(member,"another.c.obj"),row+row.split("\n",1)[1]):
            with self.assertRaises(q.Rejected): q.map_member(bad,sym,archive,member,Path("/tmp/esp32"))

if __name__=="__main__":
    unittest.main()
