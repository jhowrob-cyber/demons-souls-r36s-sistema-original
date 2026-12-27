/* Teste no PC: driver falso que se comporta como um Vulkan 1.0 rigoroso. */
#define TESTE_PC
#include "adaptador.c"

static int falhas, total;
#define CONFERE(x) do { total++; if (!(x)) { falhas++; printf("FALHOU linha %d: %s\n", __LINE__, #x); } } while (0)

static int I, F, D;
static ShaderInfo visto; static uint32_t copia[65536];
static size_t cacheTam; static uint32_t usoVisto; static const void *memNext;
static DevInfo dv; static uint32_t featVisto[N_FEAT]; static char exts[4][64];

static VkResult f_inst(const InstInfo *c, const void *a, void **o) {
    (void)a; if (c->app && c->app->api > (API_1_0 | 0xfff)) return -9; *o = &I; return 0; }
static void f_feat(void *p, uint32_t *f) { int i; (void)p; for (i = 0; i < N_FEAT; i++) f[i] = i != 7; }
static void f_props(void *p, void *o) { uint32_t *w = o; int i; (void)p; w[0] = 0x40006c; strcpy((char *)o + 20, "Falsa-G31");
    for (i = 0; i < 16; i++) ((uint8_t *)o)[276 + i] = (uint8_t)(i + 1); }
static VkResult f_ext(void *p, const char *l, uint32_t *n, ExtProp *v) { (void)p; (void)l;
    if (v) { strcpy(v[0].nome, "VK_KHR_maintenance1"); strcpy(v[1].nome, "VK_KHR_storage_buffer_storage_class"); } *n = 2; return 0; }
static VkResult f_dev(void *p, const DevInfo *c, const void *a, void **o) { uint32_t i; (void)p; (void)a; dv = *c;
    if (c->pNext) return -8;
    for (i = 0; i < c->nExt && i < 4; i++) strcpy(exts[i], c->ext[i]);
    if (c->feat) memcpy(featVisto, c->feat, sizeof featVisto);
    if (c->feat && c->feat[7]) return -8; *o = &D; return 0; }
static VkResult f_sh(void *d, const ShaderInfo *c, const void *a, uint64_t *o) { (void)d; (void)a; visto = *c;
    memcpy(copia, c->cod, c->tam); if (c->cod[1] != 0x10000) return -12; *o = 7; return 0; }
static VkResult f_cache(void *d, const CacheInfo *c, const void *a, uint64_t *o) { (void)d; (void)a; cacheTam = c->tam; *o = 8; return 0; }
static VkResult f_buf(void *d, const BufInfo *c, const void *a, uint64_t *o) { (void)d; (void)a; usoVisto = c->uso; CONFERE(c->tam == 0x123456789ull); *o = 9; return 0; }
static VkResult f_mem(void *d, const MemInfo *c, const void *a, uint64_t *o) { (void)d; (void)a; memNext = c->pNext; *o = 10; return c->tipo == 99 ? -2 : 0; }
static VkResult f_pipe(void *d, uint64_t h, uint32_t n, const void *c, const void *a, uint64_t *o) { (void)d; (void)c; (void)a; CONFERE(h == 0x1122334455667788ull && n == 3); *o = 11; return 0; }
static void f_draw(void) {}
static Fn f_gdpa(void *d, const char *n);
static Fn f_gipa(void *i, const char *n) {
    if (!strcmp(n, "vkCreateInstance")) return (Fn)f_inst;
    if (!i) return NULL;
    if (!strcmp(n, "vkGetPhysicalDeviceFeatures")) return (Fn)f_feat;
    if (!strcmp(n, "vkGetPhysicalDeviceProperties")) return (Fn)f_props;
    if (!strcmp(n, "vkEnumerateDeviceExtensionProperties")) return (Fn)f_ext;
    if (!strcmp(n, "vkCreateDevice")) return (Fn)f_dev;
    if (!strcmp(n, "vkGetDeviceProcAddr")) return (Fn)f_gdpa;
    return NULL;
}
static Fn f_gdpa(void *d, const char *n) {
    CONFERE(d == &D);
    if (!strcmp(n, "vkCreateShaderModule")) return (Fn)f_sh;
    if (!strcmp(n, "vkCreatePipelineCache")) return (Fn)f_cache;
    if (!strcmp(n, "vkCreateBuffer")) return (Fn)f_buf;
    if (!strcmp(n, "vkAllocateMemory")) return (Fn)f_mem;
    if (!strcmp(n, "vkCreateGraphicsPipelines") || !strcmp(n, "vkCreateComputePipelines")) return (Fn)f_pipe;
    if (!strcmp(n, "vkCmdDraw")) return f_draw;
    return NULL;
}
void *teste_abrir(const char *n) { return strstr(n, "rxp0-gbm") ? &D : NULL; }
void *teste_simbolo(void *l, const char *n) { (void)l; return !strcmp(n, "vkGetInstanceProcAddr") ? (void *)f_gipa : NULL; }

static uint8_t arq[4 << 20];

int main(int argc, char **argv) {
    uint32_t v = 5; void *inst = NULL, *dev = NULL; uint64_t h = 0; int i;
    Fn (*gi)(void *, const char *) = vk_icdGetInstanceProcAddr; Fn (*gd)(void *, const char *);
    AppInfo app = {0, 0, "rac", 0, 0, 0, 0x402000}; InstInfo ii = {1, 0, 0, &app, 0, 0, 0, 0};
    CONFERE(sizeof(void *) == 4); CONFERE(sizeof(BufInfo) == 40); CONFERE(sizeof(MemInfo) == 24);
    CONFERE(sizeof(DevInfo) == 40); CONFERE(sizeof(InstInfo) == 32); CONFERE(sizeof(ShaderInfo) == 20);
    CONFERE(offsetof(BufInfo, tam) == 16 && offsetof(BufInfo, uso) == 24 && offsetof(MemInfo, tam) == 8);
    CONFERE(vk_icdNegotiateLoaderICDInterfaceVersion(&v) == 0 && v == 5);
    CONFERE(((VkResult(*)(const InstInfo *, const void *, void **))gi(NULL, "vkCreateInstance"))(&ii, 0, &inst) == 0 && inst == &I);
    CONFERE(app.api == 0x402000);
    { struct { int32_t s; void *n; uint32_t f[47]; } v12 = {51, 0, {0}}; Features2 f2 = {ST_FEATURES2, &v12, {0}};
      static const char *const pede[] = {"VK_KHR_maintenance1", "VK_EXT_external_memory_dma_buf"};
      uint32_t quer[N_FEAT]; DevInfo di = {3, &v12, 0, 0, 0, 0, 0, 2, pede, quer};
      for (i = 0; i < N_FEAT; i++) quer[i] = 1;
      ((void (*)(void *, Features2 *))gi(inst, "vkGetPhysicalDeviceFeatures2"))(&F, &f2);
      CONFERE(f2.f[0] == 1 && f2.f[7] == 0); for (i = 0; i < 47; i++) CONFERE(v12.f[i] == 0);
      CONFERE(((VkResult(*)(void *, const DevInfo *, const void *, void **))gi(inst, "vkCreateDevice"))(&F, &di, 0, &dev) == 0 && dev == &D);
      CONFERE(dv.nExt == 2 && !strcmp(exts[0], pede[0]) && !strcmp(exts[1], "VK_KHR_storage_buffer_storage_class"));
      CONFERE(featVisto[0] == 1 && featVisto[7] == 0); }
    gd = (void *)gi(inst, "vkGetDeviceProcAddr"); CONFERE(gd != NULL);
    CONFERE(gd(dev, "vkCmdDraw") == f_draw && gd(dev, "vkGetBufferDeviceAddress") != NULL && gd(dev, "vkNaoExiste") == NULL);
    { uint8_t c[64] = {32}; CacheInfo ci = {17, 0, 0, 64, c}; VkResult (*f)(void *, const CacheInfo *, const void *, uint64_t *) = (void *)gd(dev, "vkCreatePipelineCache");
      CONFERE(f(dev, &ci, 0, &h) == 0 && cacheTam == 0); for (i = 0; i < 16; i++) c[16 + i] = (uint8_t)(i + 1);
      CONFERE(f(dev, &ci, 0, &h) == 0 && cacheTam == 64); }
    { BufInfo b = {12, 0, 0, 0x123456789ull, 0x20080, 0, 0, 0}; VkResult (*f)(void *, const BufInfo *, const void *, uint64_t *) = (void *)gd(dev, "vkCreateBuffer");
      CONFERE(f(dev, &b, 0, &h) == 0 && usoVisto == 0x80); }
    { Cadeia fl = {ST_ALLOC_FLAGS, 0}, de = {1000127001, 0}; MemInfo m = {5, &fl, 4096, 0}; VkResult (*f)(void *, const MemInfo *, const void *, uint64_t *) = (void *)gd(dev, "vkAllocateMemory");
      CONFERE(f(dev, &m, 0, &h) == 0 && memNext == NULL); m.pNext = &de; CONFERE(f(dev, &m, 0, &h) == 0 && memNext == &de); m.tipo = 99; CONFERE(f(dev, &m, 0, &h) == -2); }
    { VkResult (*f)(void *, uint64_t, uint32_t, const void *, const void *, uint64_t *) = (void *)gd(dev, "vkCreateGraphicsPipelines");
      CONFERE(f(dev, 0x1122334455667788ull, 3, 0, 0, &h) == 0 && h == 11); }
    { VkResult (*f)(void *, const ShaderInfo *, const void *, uint64_t *) = (void *)gd(dev, "vkCreateShaderModule");
      uint32_t sb[] = {SPIRV_MAGICO, 0x10300, 0, 9, 0, (2 << 16) | 17, 1, (3 << 16) | 14, 0, 1, (4 << 16) | 59, 2, 3, 12};
      ShaderInfo s = {16, 0, 0, sizeof sb, sb};
      CONFERE(f(dev, &s, 0, &h) == 0 && visto.tam == sizeof sb + 44 && copia[7] == ((11u << 16) | 10) && copia[18] == sb[7]);
      sb[13] = 2; CONFERE(f(dev, &s, 0, &h) == 0 && visto.tam == sizeof sb && copia[1] == 0x10000 && sb[1] == 0x10300);
      /* shaders de verdade do jogo, extraidos do pacote */
      for (i = 1; i < argc; i++) { FILE *a = fopen(argv[i], "rb"); size_t n; if (!a) { CONFERE(!"arquivo"); continue; }
        while (fread(&n, 4, 1, a) == 1) { CONFERE(n < sizeof arq && fread(arq, 1, n, a) == n); s.cod = (void *)arq; s.tam = n;
          CONFERE(f(dev, &s, 0, &h) == 0 && visto.tam == n && !memcmp(copia + 2, arq + 8, n - 8)); } fclose(a); } }
    printf("%d verificacoes, %d falhas\n", total, falhas);
    return falhas != 0;
}
