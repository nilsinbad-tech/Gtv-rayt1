#include <jni.h>
#include <android/log.h>
#include <vulkan/vulkan.h>
#include <link.h>
#include <elf.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <limits.h>
#include <cstdint>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <type_traits>

// Runtime probe only: capture shader modules and pipeline-stage metadata; no render output is changed.
#define BOTDER_TAG "BOTDER_RENDER"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, BOTDER_TAG, __VA_ARGS__)
#define LOGW(...) __android_log_print(ANDROID_LOG_WARN, BOTDER_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, BOTDER_TAG, __VA_ARGS__)

namespace {
std::string g_capture_dir;
std::mutex g_capture_mutex;
std::unordered_set<uint64_t> g_seen_shader_hashes;
std::unordered_map<uint64_t, uint64_t> g_shader_handles;
uint64_t g_captured_count = 0;
uint64_t g_total_capture_bytes = 0;
uint64_t g_pipeline_count = 0;

using CreateShaderModuleFn = PFN_vkCreateShaderModule;
using CreateGraphicsPipelinesFn = PFN_vkCreateGraphicsPipelines;
CreateShaderModuleFn g_real_create_shader_module = nullptr;
CreateGraphicsPipelinesFn g_real_create_graphics_pipelines = nullptr;

template <typename T>
uint64_t handle_u64(T handle) {
    if constexpr (std::is_pointer<T>::value) {
        return static_cast<uint64_t>(reinterpret_cast<uintptr_t>(handle));
    } else {
        return static_cast<uint64_t>(handle);
    }
}

uint64_t fnv1a64(const void* ptr, size_t size) {
    const auto* bytes = static_cast<const uint8_t*>(ptr);
    uint64_t hash = 14695981039346656037ull;
    for (size_t i = 0; i < size; ++i) {
        hash ^= bytes[i];
        hash *= 1099511628211ull;
    }
    return hash;
}

void append_line(const char* file_name, const std::string& line) {
    if (g_capture_dir.empty()) return;
    char path[PATH_MAX];
    std::snprintf(path, sizeof(path), "%s/%s", g_capture_dir.c_str(), file_name);
    FILE* file = std::fopen(path, "ab");
    if (!file) {
        LOGW("Could not open capture manifest: %s", path);
        return;
    }
    std::fwrite(line.data(), 1, line.size(), file);
    std::fwrite("\n", 1, 1, file);
    std::fclose(file);
}

uint64_t capture_shader_bytes(const VkShaderModuleCreateInfo* info) {
    if (!info || !info->pCode || info->codeSize < 20 ||
        info->codeSize > (4u * 1024u * 1024u) || (info->codeSize & 3u) != 0) {
        return 0;
    }
    if (info->pCode[0] != 0x07230203u) {
        return 0;
    }

    const uint64_t hash = fnv1a64(info->pCode, info->codeSize);
    std::lock_guard<std::mutex> lock(g_capture_mutex);
    if (g_seen_shader_hashes.find(hash) != g_seen_shader_hashes.end()) {
        return hash;
    }
    if (g_captured_count >= 1024 ||
        g_total_capture_bytes + info->codeSize > (64ull * 1024ull * 1024ull)) {
        return 0;
    }
    g_seen_shader_hashes.insert(hash);

    char file_name[80];
    std::snprintf(file_name, sizeof(file_name), "shader_%016llx.spv",
                  static_cast<unsigned long long>(hash));
    char path[PATH_MAX];
    std::snprintf(path, sizeof(path), "%s/%s", g_capture_dir.c_str(), file_name);

    FILE* file = std::fopen(path, "wb");
    if (!file) {
        LOGW("Could not write SPIR-V capture: %s", path);
        return hash;
    }
    const size_t written = std::fwrite(info->pCode, 1, info->codeSize, file);
    std::fclose(file);
    if (written != info->codeSize) {
        std::remove(path);
        LOGW("Incomplete SPIR-V capture for hash %016llx",
             static_cast<unsigned long long>(hash));
        return hash;
    }

    ++g_captured_count;
    g_total_capture_bytes += info->codeSize;
    char line[192];
    std::snprintf(line, sizeof(line), "%016llx\t%zu\t%s",
                  static_cast<unsigned long long>(hash), info->codeSize, file_name);
    append_line("shader_modules.tsv", line);
    LOGI("Captured SPIR-V module #%llu hash=%016llx size=%zu",
         static_cast<unsigned long long>(g_captured_count),
         static_cast<unsigned long long>(hash), info->codeSize);
    return hash;
}

VKAPI_ATTR VkResult VKAPI_CALL botder_vkCreateShaderModule(
    VkDevice device,
    const VkShaderModuleCreateInfo* create_info,
    const VkAllocationCallbacks* allocator,
    VkShaderModule* shader_module) {

    if (!g_real_create_shader_module) return VK_ERROR_INITIALIZATION_FAILED;

    const uint64_t hash = capture_shader_bytes(create_info);
    const VkResult result = g_real_create_shader_module(device, create_info, allocator, shader_module);

    if (result == VK_SUCCESS && shader_module && *shader_module && hash != 0) {
        std::lock_guard<std::mutex> lock(g_capture_mutex);
        g_shader_handles[handle_u64(*shader_module)] = hash;
        char line[160];
        std::snprintf(line, sizeof(line), "%016llx\t%016llx",
                      static_cast<unsigned long long>(handle_u64(*shader_module)),
                      static_cast<unsigned long long>(hash));
        append_line("shader_handles.tsv", line);
    }
    return result;
}

VKAPI_ATTR VkResult VKAPI_CALL botder_vkCreateGraphicsPipelines(
    VkDevice device,
    VkPipelineCache pipeline_cache,
    uint32_t create_info_count,
    const VkGraphicsPipelineCreateInfo* create_infos,
    const VkAllocationCallbacks* allocator,
    VkPipeline* pipelines) {

    if (!g_real_create_graphics_pipelines) return VK_ERROR_INITIALIZATION_FAILED;
    const VkResult result = g_real_create_graphics_pipelines(
        device, pipeline_cache, create_info_count, create_infos, allocator, pipelines);

    if (result != VK_SUCCESS || !create_infos || !pipelines) return result;

    std::lock_guard<std::mutex> lock(g_capture_mutex);
    for (uint32_t i = 0; i < create_info_count; ++i) {
        const uint64_t pipeline_handle = handle_u64(pipelines[i]);
        const uint64_t render_pass = handle_u64(create_infos[i].renderPass);
        for (uint32_t stage_index = 0; stage_index < create_infos[i].stageCount; ++stage_index) {
            const VkPipelineShaderStageCreateInfo& stage = create_infos[i].pStages[stage_index];
            const uint64_t module_handle = handle_u64(stage.module);
            const auto found = g_shader_handles.find(module_handle);
            const uint64_t hash = found == g_shader_handles.end() ? 0 : found->second;
            char line[512];
            std::snprintf(line, sizeof(line),
                          "%016llx\t%016llx\t%016llx\t%u\t%s",
                          static_cast<unsigned long long>(pipeline_handle),
                          static_cast<unsigned long long>(render_pass),
                          static_cast<unsigned long long>(module_handle),
                          static_cast<unsigned int>(stage.stage),
                          stage.pName ? stage.pName : "unknown");
            append_line("pipeline_stages.tsv", line);
            if (hash != 0) {
                char hash_line[128];
                std::snprintf(hash_line, sizeof(hash_line), "%016llx\t%016llx",
                              static_cast<unsigned long long>(pipeline_handle),
                              static_cast<unsigned long long>(hash));
                append_line("pipeline_shader_hashes.tsv", hash_line);
            }
        }
        ++g_pipeline_count;
    }
    if ((g_pipeline_count & 127u) == 0) {
        LOGI("Observed %llu graphics pipeline create-info records",
             static_cast<unsigned long long>(g_pipeline_count));
    }
    return result;
}

uintptr_t dynamic_pointer(uintptr_t base, ElfW(Addr) value) {
    const uintptr_t raw = static_cast<uintptr_t>(value);
    return raw < base ? base + raw : raw;
}

bool patch_slot(void** slot, void* replacement) {
    if (!slot || !replacement) return false;
    const long page_size = sysconf(_SC_PAGESIZE);
    if (page_size <= 0) return false;
    const uintptr_t address = reinterpret_cast<uintptr_t>(slot);
    const uintptr_t page = address & ~static_cast<uintptr_t>(page_size - 1);
    if (mprotect(reinterpret_cast<void*>(page), static_cast<size_t>(page_size),
                 PROT_READ | PROT_WRITE) != 0) {
        LOGW("mprotect failed for GOT slot %p: %s", slot, std::strerror(errno));
        return false;
    }
    __atomic_store_n(slot, replacement, __ATOMIC_RELEASE);
    __builtin___clear_cache(reinterpret_cast<char*>(slot),
                            reinterpret_cast<char*>(slot) + sizeof(void*));
    if (mprotect(reinterpret_cast<void*>(page), static_cast<size_t>(page_size),
                 PROT_READ) != 0) {
        LOGW("Could not restore read-only protection for GOT page %p", reinterpret_cast<void*>(page));
    }
    return true;
}

struct HookContext {
    uintptr_t base = 0;
    uintptr_t symtab = 0;
    uintptr_t strtab = 0;
    uintptr_t jmprel = 0;
    size_t pltrelsz = 0;
    ElfW(Xword) pltrel = DT_RELA;
    bool found_engine = false;
    int patched = 0;
    std::string engine_path;
};

int patch_engine_callback(struct dl_phdr_info* info, size_t, void* opaque) {
    auto* context = static_cast<HookContext*>(opaque);
    if (!info || !info->dlpi_name || !*info->dlpi_name) return 0;

    const std::string path(info->dlpi_name);
    const bool selected_engine =
        path.find("/ns/e161/") != std::string::npos ||
        path.find("/ns/e173/") != std::string::npos;
    if (!selected_engine) return 0;

    context->base = static_cast<uintptr_t>(info->dlpi_addr);
    context->engine_path = path;

    const ElfW(Phdr)* dynamic_phdr = nullptr;
    for (ElfW(Half) i = 0; i < info->dlpi_phnum; ++i) {
        if (info->dlpi_phdr[i].p_type == PT_DYNAMIC) {
            dynamic_phdr = &info->dlpi_phdr[i];
            break;
        }
    }
    if (!dynamic_phdr) {
        LOGE("Selected engine has no PT_DYNAMIC: %s", path.c_str());
        context->found_engine = true;
        return 1;
    }

    auto* dynamic = reinterpret_cast<ElfW(Dyn)*>(
        context->base + dynamic_phdr->p_vaddr);
    for (ElfW(Dyn)* entry = dynamic; entry->d_tag != DT_NULL; ++entry) {
        switch (entry->d_tag) {
            case DT_SYMTAB:
                context->symtab = dynamic_pointer(context->base, entry->d_un.d_ptr);
                break;
            case DT_STRTAB:
                context->strtab = dynamic_pointer(context->base, entry->d_un.d_ptr);
                break;
            case DT_JMPREL:
                context->jmprel = dynamic_pointer(context->base, entry->d_un.d_ptr);
                break;
            case DT_PLTRELSZ:
                context->pltrelsz = static_cast<size_t>(entry->d_un.d_val);
                break;
            case DT_PLTREL:
                context->pltrel = entry->d_un.d_val;
                break;
            default:
                break;
        }
    }

    context->found_engine = true;
    if (!context->symtab || !context->strtab || !context->jmprel ||
        context->pltrelsz == 0 || context->pltrel != DT_RELA) {
        LOGE("Engine PLT metadata incomplete: %s", path.c_str());
        return 1;
    }

    const size_t count = context->pltrelsz / sizeof(ElfW(Rela));
    auto* relocations = reinterpret_cast<ElfW(Rela)*>(context->jmprel);
    for (size_t i = 0; i < count; ++i) {
        const ElfW(Rela)& relocation = relocations[i];
        const unsigned int type = ELF64_R_TYPE(relocation.r_info);
        if (type != R_AARCH64_JUMP_SLOT && type != R_AARCH64_GLOB_DAT) continue;

        const size_t symbol_index = ELF64_R_SYM(relocation.r_info);
        const auto* symbols = reinterpret_cast<ElfW(Sym)*>(context->symtab);
        const char* name = reinterpret_cast<const char*>(context->strtab + symbols[symbol_index].st_name);
        if (!name) continue;

        void** slot = reinterpret_cast<void**>(context->base + relocation.r_offset);
        if (std::strcmp(name, "vkCreateShaderModule") == 0) {
            if (!g_real_create_shader_module) {
                g_real_create_shader_module = reinterpret_cast<CreateShaderModuleFn>(*slot);
            }
            if (g_real_create_shader_module &&
                patch_slot(slot, reinterpret_cast<void*>(botder_vkCreateShaderModule))) {
                ++context->patched;
                LOGI("Hooked vkCreateShaderModule at %p", slot);
            }
        } else if (std::strcmp(name, "vkCreateGraphicsPipelines") == 0) {
            if (!g_real_create_graphics_pipelines) {
                g_real_create_graphics_pipelines = reinterpret_cast<CreateGraphicsPipelinesFn>(*slot);
            }
            if (g_real_create_graphics_pipelines &&
                patch_slot(slot, reinterpret_cast<void*>(botder_vkCreateGraphicsPipelines))) {
                ++context->patched;
                LOGI("Hooked vkCreateGraphicsPipelines at %p", slot);
            }
        }
    }

    LOGI("Engine hook scan finished: %s; patched=%d", path.c_str(), context->patched);
    return 1;
}

int install_hooks() {
    // SAFETY BUILD: do not patch the engine's Vulkan PLT/GOT slots.
    // The previous probe read caller-owned shader memory inside vkCreateShaderModule
    // and modified engine relocation slots; both are disabled for crash isolation.
    LOGI("BOTDER native render probe loaded; shader capture bridge is active, Vulkan interception remains disabled for stability");
    return 0;
}
}  // namespace

extern "C" JNIEXPORT jint JNICALL
Java_com_thegwchr_fuzzy_BOTDERNative_nativeInit(JNIEnv* env, jclass, jstring output_directory) {
    if (!output_directory) return 0;
    const char* path = env->GetStringUTFChars(output_directory, nullptr);
    if (!path) return 0;
    g_capture_dir.assign(path);
    env->ReleaseStringUTFChars(output_directory, path);

    if (mkdir(g_capture_dir.c_str(), 0775) != 0 && errno != EEXIST) {
        LOGE("Could not create capture directory %s: %s",
             g_capture_dir.c_str(), std::strerror(errno));
        return 0;
    }

    const int patched = install_hooks();
    LOGI("Capture output directory: %s", g_capture_dir.c_str());
    return patched;
}

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM*, void*) {
    return JNI_VERSION_1_6;
}
