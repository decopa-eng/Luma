#if !defined(LUMA_WEB_ASSET_QUALIFICATION_ONLY) || LUMA_WEB_ASSET_QUALIFICATION_ONLY != 1
#error "Non-product qualification only"
#endif

#ifdef LUMA_WEB_ASSET_EMBEDDED
extern "C" {
extern const unsigned char luma_qual_web_index_html[];
extern const unsigned char luma_qual_web_app_js[];
extern const unsigned char luma_qual_web_style_css[];
extern const unsigned char luma_qual_web_demo_model_js[];
extern const unsigned char luma_qual_web_registry_generated_js[];
}
#endif

// Address-only retention witness. No data dereference, network, GPIO,
// decoding, rendering, allocation or other interface. Never execute.
extern "C" void app_main() noexcept {
#ifdef LUMA_WEB_ASSET_EMBEDDED
    asm volatile("" : : "r"(luma_qual_web_index_html) : "memory");
    asm volatile("" : : "r"(luma_qual_web_app_js) : "memory");
    asm volatile("" : : "r"(luma_qual_web_style_css) : "memory");
    asm volatile("" : : "r"(luma_qual_web_demo_model_js) : "memory");
    asm volatile("" : : "r"(luma_qual_web_registry_generated_js) : "memory");
#endif
}
