/*
 * Adaptador Vulkan 1.0 para o port des-vita no ArkOS (R36S, Mali r13p0).
 *
 * O jogo abre o driver direto (sem o loader) e exige dois simbolos "vk_icd*"
 * que o r13p0 nao exporta. Esta biblioteca exporta esses simbolos, repassa
 * tudo ao driver original e traduz o pouco que o jogo pede acima do 1.0.
 * O driver do sistema nao e alterado.
 */
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef TESTE_PC
void *teste_abrir(const char *nome);
void *teste_simbolo(void *lib, const char *nome);
#define ABRIR(n) teste_abrir(n)
#define SIMBOLO(l, n) teste_simbolo(l, n)
#define ERRO() "teste"
#else
#include <dlfcn.h>
#define ABRIR(n) dlopen(n, RTLD_NOW | RTLD_LOCAL)
#define SIMBOLO(l, n) dlsym(l, n)
#define ERRO() dlerror()
#endif

#define EXPORTA __attribute__((visibility("default")))
#define API_1_0 0x00400000u
#define SPIRV_MAGICO 0x07230203u
#define MAX_EXT 48

/* sTypes usados */
enum {
    ST_ALLOC_FLAGS = 1000060000,
    ST_FEATURES2 = 1000059000,
    ST_EXT_MEM_BUFFER = 1000072000
};

typedef int32_t VkResult;
typedef void (*Fn)(void);
typedef struct Cadeia { int32_t sType; const struct Cadeia *pNext; } Cadeia;

typedef struct {
    int32_t sType; const void *pNext;
    const char *app; uint32_t appVer; const char *eng; uint32_t engVer; uint32_t api;
} AppInfo;
typedef struct {
    int32_t sType; const void *pNext; uint32_t flags; const AppInfo *app;
    uint32_t nLay; const char *const *lay; uint32_t nExt; const char *const *ext;
} InstInfo;
typedef struct {
    int32_t sType; const void *pNext; uint32_t flags;
    uint32_t nFila; const void *filas;
    uint32_t nLay; const char *const *lay; uint32_t nExt; const char *const *ext;
    const uint32_t *feat;
} DevInfo;
typedef struct { int32_t sType; const void *pNext; uint32_t flags; size_t tam; const uint32_t *cod; } ShaderInfo;
typedef struct { int32_t sType; const void *pNext; uint32_t flags; size_t tam; const void *dados; } CacheInfo;
typedef struct {
    int32_t sType; const void *pNext; uint32_t flags; uint64_t tam; uint32_t uso;
    int32_t modo; uint32_t nFam; const uint32_t *fam;
} BufInfo;
typedef struct { int32_t sType; const void *pNext; uint64_t tam; uint32_t tipo; } MemInfo;
typedef struct { char nome[256]; uint32_t ver; } ExtProp;
#define N_FEAT 55
typedef struct { int32_t sType; void *pNext; uint32_t f[N_FEAT]; } Features2;

/* Layout de 32 bits exigido pelo driver; quebra a compilacao se mudar. */
_Static_assert(sizeof(void *) == 4 && sizeof(BufInfo) == 40 && sizeof(MemInfo) == 24, "layout");
_Static_assert(offsetof(BufInfo, tam) == 16 && offsetof(BufInfo, uso) == 24 && offsetof(MemInfo, tam) == 8, "layout");
_Static_assert(sizeof(DevInfo) == 40 && sizeof(InstInfo) == 32 && sizeof(ShaderInfo) == 20 && sizeof(Features2) == 228, "layout");

static void *g_lib;
static Fn (*g_gipa)(void *, const char *);
static Fn (*g_gdpa)(void *, const char *);
static void *g_inst, *g_fis;
static uint8_t g_uuid[16];
static int g_temUuid, g_tentou;

/* funcoes reais */
static VkResult (*r_CreateInstance)(const InstInfo *, const void *, void **);
static VkResult (*r_CreateDevice)(void *, const DevInfo *, const void *, void **);
static void (*r_Features)(void *, uint32_t *);
static void (*r_Props)(void *, void *);
static VkResult (*r_EnumExt)(void *, const char *, uint32_t *, ExtProp *);
static VkResult (*r_Shader)(void *, const ShaderInfo *, const void *, uint64_t *);
static VkResult (*r_Cache)(void *, const CacheInfo *, const void *, uint64_t *);
static VkResult (*r_Buffer)(void *, const BufInfo *, const void *, uint64_t *);
static VkResult (*r_Mem)(void *, const MemInfo *, const void *, uint64_t *);
static VkResult (*r_Pipe)(void *, uint64_t, uint32_t, const void *, const void *, uint64_t *);
static VkResult (*r_Comp)(void *, uint64_t, uint32_t, const void *, const void *, uint64_t *);

static void diz(const char *f, ...) {
    va_list a;
    fputs("[ADAPTADOR] ", stderr);
    va_start(a, f); vfprintf(stderr, f, a); va_end(a);
    fputc('\n', stderr);
    fflush(stderr);
}

static int abre(void) {
    /* O primeiro caminho e o mesmo arquivo que o EGL do ArkOS usa: assim o
     * processo fica com UMA copia do driver, e nao duas. */
    static const char *const nomes[] = {
        "/usr/local/lib/arm-linux-gnueabihf/libmali-bifrost-g31-rxp0-gbm.so",
        "/usr/local/lib/arm-linux-gnueabihf/libmali.so",
        "libmali.so", "libEGL.so.1",
    };
    const char *f = getenv("ADAPTADOR_DRIVER");
    unsigned i;
    if (g_gipa) return 1;
    if (g_tentou) return 0;
    g_tentou = 1;
    for (i = 0; i < 1 + sizeof nomes / sizeof *nomes; i++) {
        const char *n = i ? nomes[i - 1] : f;
        void *l;
        if (!n || !*n) continue;
        l = ABRIR(n);
        if (!l) { diz("nao abriu %s: %s", n, ERRO()); continue; }
        g_gipa = (Fn(*)(void *, const char *))SIMBOLO(l, "vk_icdGetInstanceProcAddr");
        if (!g_gipa) g_gipa = (Fn(*)(void *, const char *))SIMBOLO(l, "vkGetInstanceProcAddr");
        if (g_gipa) { g_lib = l; diz("driver real: %s", n); return 1; }
        diz("%s nao tem Vulkan", n);
    }
    diz("ERRO: nenhum driver Vulkan encontrado");
    return 0;
}

static Fn real_inst(void *inst, const char *n) {
    Fn p = g_gipa ? g_gipa(inst, n) : NULL;
    if (!p && g_lib) p = (Fn)SIMBOLO(g_lib, n);
    return p;
}
static Fn real_dev(void *dev, const char *n) {
    Fn p = g_gdpa ? g_gdpa(dev, n) : NULL;
    return p ? p : real_inst(g_inst, n);
}

static int tem_ext(const ExtProp *v, uint32_t n, const char *nome) {
    uint32_t i;
    for (i = 0; i < n; i++) if (!strcmp(v[i].nome, nome)) return 1;
    return 0;
}

static VkResult a_CreateInstance(const InstInfo *ci, const void *al, void **out) {
    InstInfo i = *ci;
    AppInfo a;
    VkResult r;
    r_CreateInstance = (void *)real_inst(NULL, "vkCreateInstance");
    if (!r_CreateInstance) { diz("driver sem vkCreateInstance"); return -3; }
    if (i.app) {
        a = *i.app;
        if (a.api > (API_1_0 | 0xfff)) {
            diz("jogo pediu Vulkan %u.%u; pedindo 1.0 ao driver", a.api >> 22, (a.api >> 12) & 0x3ff);
            a.api = API_1_0;
        }
        i.app = &a;
    }
    r = r_CreateInstance(&i, al, out);
    diz("vkCreateInstance = %d", r);
    if (r == 0) g_inst = *out;
    return r;
}

static void a_Features2(void *fis, Features2 *f) {
    /* As estruturas encadeadas (1.1/1.2) ficam zeradas: "nao suportado". */
    if (!r_Features) r_Features = (void *)real_inst(g_inst, "vkGetPhysicalDeviceFeatures");
    if (r_Features) r_Features(fis, f->f);
}

static VkResult a_CreateDevice(void *fis, const DevInfo *ci, const void *al, void **out) {
    DevInfo d = *ci;
    const Cadeia *c;
    const char *ext[MAX_EXT];
    uint32_t feat[N_FEAT], disp[N_FEAT], n = 0, k = 0, i;
    ExtProp *v = NULL;
    VkResult r;
    const char *extra = "VK_KHR_storage_buffer_storage_class";

    r_CreateDevice = (void *)real_inst(g_inst, "vkCreateDevice");
    r_EnumExt = (void *)real_inst(g_inst, "vkEnumerateDeviceExtensionProperties");
    r_Features = (void *)real_inst(g_inst, "vkGetPhysicalDeviceFeatures");
    if (!r_CreateDevice || !r_EnumExt || !r_Features) { diz("driver incompleto"); return -3; }
    g_fis = fis;

    for (c = d.pNext; c; c = c->pNext) {
        diz("vkCreateDevice: estrutura %d retirada", (int)c->sType);
        if (c->sType == ST_FEATURES2 && !d.feat) d.feat = ((const Features2 *)c)->f;
    }
    d.pNext = NULL;

    if (r_EnumExt(fis, NULL, &n, NULL) == 0 && n && (v = calloc(n, sizeof *v)))
        r_EnumExt(fis, NULL, &n, v);
    if (!v) n = 0;
    for (i = 0; i < d.nExt && k < MAX_EXT - 1; i++) {
        if (tem_ext(v, n, d.ext[i])) { ext[k++] = d.ext[i]; if (!strcmp(d.ext[i], extra)) extra = NULL; }
        else diz("extensao ausente no driver, ignorada: %s", d.ext[i]);
    }
    if (extra && tem_ext(v, n, extra)) ext[k++] = extra;
    free(v);
    d.ext = ext; d.nExt = k;

    if (d.feat) {
        memset(disp, 0, sizeof disp);
        r_Features(fis, disp);
        for (i = 0; i < N_FEAT; i++) {
            feat[i] = d.feat[i] && disp[i];
            if (d.feat[i] && !disp[i]) diz("recurso %u nao suportado, desligado", i);
        }
        d.feat = feat;
    }
    r = r_CreateDevice(fis, &d, al, out);
    diz("vkCreateDevice = %d (%u extensoes)", r, k);
    if (r == 0) {
        g_gdpa = (void *)real_inst(g_inst, "vkGetDeviceProcAddr");
        r_Shader = (void *)real_dev(*out, "vkCreateShaderModule");
        r_Cache = (void *)real_dev(*out, "vkCreatePipelineCache");
        r_Buffer = (void *)real_dev(*out, "vkCreateBuffer");
        r_Mem = (void *)real_dev(*out, "vkAllocateMemory");
        r_Pipe = (void *)real_dev(*out, "vkCreateGraphicsPipelines");
        r_Comp = (void *)real_dev(*out, "vkCreateComputePipelines");
        r_Props = (void *)real_inst(g_inst, "vkGetPhysicalDeviceProperties");
        if (r_Props) {
            uint64_t p[512];
            const uint32_t *w = (const uint32_t *)p;
            memset(p, 0, sizeof p);
            r_Props(fis, p);
            memcpy(g_uuid, (const char *)p + 276, 16);
            g_temUuid = 1;
            diz("GPU: %s, api %u.%u.%u", (const char *)p + 20, w[0] >> 22, (w[0] >> 12) & 0x3ff, w[0] & 0xfff);
        }
    }
    return r;
}

/* SPIR-V 1.1..1.5 -> 1.0. So o cabecalho muda; a classe StorageBuffer (1.3)
 * vira a extensao equivalente, que este driver tem. */
static uint32_t *rebaixa(const uint32_t *o, size_t n, size_t *sai) {
    static const char nome[] = "SPV_KHR_storage_buffer_storage_class";
    size_t i = 5, corte = 5, lit = (sizeof nome + 3) / 4, m;
    int sb = 0, ja = 0;
    uint32_t *s;
    if (n < 5 || o[0] != SPIRV_MAGICO || o[1] <= 0x10000u) return NULL;
    while (i < n) {
        uint32_t t = o[i] >> 16, op = o[i] & 0xffff;
        if (!t || i + t > n) return NULL;
        if (op == 17) corte = i + t;                       /* OpCapability */
        if (op == 10 && t >= 1 + lit && !memcmp(o + i + 1, nome, sizeof nome)) ja = 1;
        if (op == 59 && t >= 4 && o[i + 3] == 12) sb = 1;   /* StorageBuffer */
        if (op == 32 && t >= 4 && o[i + 2] == 12) sb = 1;
        i += t;
    }
    m = (sb && !ja) ? 1 + lit : 0;
    s = calloc(n + m, 4);
    if (!s) return NULL;
    memcpy(s, o, corte * 4);
    if (m) { s[corte] = (uint32_t)(m << 16) | 10; memcpy(s + corte + 1, nome, sizeof nome); }
    memcpy(s + corte + m, o + corte, (n - corte) * 4);
    s[1] = 0x10000u;
    *sai = n + m;
    return s;
}

static VkResult a_Shader(void *dev, const ShaderInfo *ci, const void *al, uint64_t *out) {
    static int avisou;
    ShaderInfo s = *ci;
    size_t n = 0;
    uint32_t *novo = rebaixa(ci->cod, ci->tam / 4, &n);
    VkResult r;
    if (novo) {
        if (!avisou) { avisou = 1; diz("shaders SPIR-V %x convertidos para 1.0", (unsigned)ci->cod[1]); }
        s.cod = novo; s.tam = n * 4;
    }
    r = r_Shader(dev, &s, al, out);
    if (r) diz("vkCreateShaderModule = %d (%u bytes)", r, (unsigned)ci->tam);
    free(novo);
    return r;
}

static VkResult a_Cache(void *dev, const CacheInfo *ci, const void *al, uint64_t *out) {
    CacheInfo c = *ci;
    /* O cache pronto do pacote foi gerado por outro driver: nao entregar. */
    if (c.tam && (c.tam < 32 || !c.dados || !g_temUuid ||
                  memcmp((const char *)c.dados + 16, g_uuid, 16))) {
        diz("cache de pipelines de outro driver descartado (%u bytes)", (unsigned)c.tam);
        c.tam = 0; c.dados = NULL;
    }
    return r_Cache(dev, &c, al, out);
}

static VkResult a_Buffer(void *dev, const BufInfo *ci, const void *al, uint64_t *out) {
    BufInfo b = *ci;
    VkResult r;
    b.uso &= 0x1ffu;                 /* so os usos que existem no 1.0 */
    r = r_Buffer(dev, &b, al, out);
    if (r) diz("vkCreateBuffer = %d (uso %x)", r, (unsigned)ci->uso);
    return r;
}

static VkResult a_Mem(void *dev, const MemInfo *ci, const void *al, uint64_t *out) {
    MemInfo m = *ci;
    const Cadeia *c = m.pNext;
    VkResult r;
    if (c && c->sType == ST_ALLOC_FLAGS) m.pNext = c->pNext;
    r = r_Mem(dev, &m, al, out);
    if (r) diz("vkAllocateMemory = %d (%u KiB, tipo %u)", r, (unsigned)(m.tam >> 10), m.tipo);
    return r;
}

static VkResult a_Pipe(void *dev, uint64_t cache, uint32_t n, const void *ci, const void *al, uint64_t *out) {
    VkResult r = r_Pipe(dev, cache, n, ci, al, out);
    if (r) diz("vkCreateGraphicsPipelines = %d", r);
    return r;
}
static VkResult a_Comp(void *dev, uint64_t cache, uint32_t n, const void *ci, const void *al, uint64_t *out) {
    VkResult r = r_Comp(dev, cache, n, ci, al, out);
    if (r) diz("vkCreateComputePipelines = %d", r);
    return r;
}

static uint64_t a_Endereco(void *dev, const void *info) {
    static int avisou;
    (void)dev; (void)info;
    if (!avisou) { avisou = 1; diz("AVISO: o jogo pediu endereco de buffer (nao existe no 1.0)"); }
    return 0;
}

static Fn a_gdpa(void *dev, const char *n);
static Fn a_gipa(void *inst, const char *n);

static const struct { const char *nome; Fn fn; } TROCAS[] = {
    {"vkCreateInstance", (Fn)a_CreateInstance},
    {"vkGetInstanceProcAddr", (Fn)a_gipa},
    {"vkGetDeviceProcAddr", (Fn)a_gdpa},
    {"vkGetPhysicalDeviceFeatures2", (Fn)a_Features2},
    {"vkGetPhysicalDeviceFeatures2KHR", (Fn)a_Features2},
    {"vkCreateDevice", (Fn)a_CreateDevice},
    {"vkCreateShaderModule", (Fn)a_Shader},
    {"vkCreatePipelineCache", (Fn)a_Cache},
    {"vkCreateBuffer", (Fn)a_Buffer},
    {"vkAllocateMemory", (Fn)a_Mem},
    {"vkCreateGraphicsPipelines", (Fn)a_Pipe},
    {"vkCreateComputePipelines", (Fn)a_Comp},
    {"vkGetBufferDeviceAddress", (Fn)a_Endereco},
};

static Fn troca(const char *n) {
    unsigned i;
    for (i = 0; i < sizeof TROCAS / sizeof *TROCAS; i++)
        if (!strcmp(n, TROCAS[i].nome)) return TROCAS[i].fn;
    return NULL;
}

static Fn a_gdpa(void *dev, const char *n) {
    Fn p = troca(n);
    if (!p) p = real_dev(dev, n);
    if (!p) diz("funcao ausente no driver: %s", n);
    return p;
}
static Fn a_gipa(void *inst, const char *n) {
    Fn p;
    if (!abre()) return NULL;
    p = troca(n);
    if (!p) p = real_inst(inst, n);
    if (!p) diz("funcao ausente no driver: %s", n);
    return p;
}

EXPORTA Fn vk_icdGetInstanceProcAddr(void *inst, const char *n) { return a_gipa(inst, n); }

EXPORTA VkResult vk_icdNegotiateLoaderICDInterfaceVersion(uint32_t *v) {
    diz("versao 1 carregada");
    if (!abre()) return -9;
    if (v && *v > 5) *v = 5;
    return 0;
}
