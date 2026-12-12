# BOTDER Graphics Edition — integración Vulkan y captura de shaders

## Base y preservación
- APK base: GTA V Clean Project v2.0, release `Gatray`.
- SHA-256 original: `f52d736cb9c72b7a00c4d5c89dcd0a71fa6b1a29e73097e9f1aa94e752561b9e`.
- Los binarios originales `lib/arm64-v8a/*.so`, `assets/engine/e161.bin`, `assets/engine/e173.bin` y `assets/pipeline-seed.list` se comparan byte por byte en la compilación.
- La sección de gráficos normal no se usa como motor BOTDER ni se reemplaza.
- Los cambios son una copia privada/offline; se conserva la atribución y el aviso original.

## Hechos confirmados
1. `GTAVNativeActivity.onCreate` configura `GTAV_VULKAN_DRIVER`, `GTAV_GAME_DIR` y `GTAV_USER_DIR`.
2. Antes de llamar a `NativeActivity.onCreate`, ejecuta `NSEngine.openiv()`; ese método extrae y carga el motor elegido (`e161.bin` o `e173.bin`) y después carga la biblioteca auxiliar correspondiente.
3. El motor e161/e173 importa funciones Vulkan como `vkCreateShaderModule`, `vkCreateGraphicsPipelines`, `vkCreateImage`, `vkCreateFramebuffer`, `vkCmdBeginRenderPass`, `vkQueueSubmit` y `vkQueuePresentKHR`.
4. Los binarios del motor no contienen módulos SPIR-V embebidos validados por `spirv-val`. El archivo `pipeline-seed.list` empieza con la firma `GVPL`; no es una colección de shaders SPIR-V.
5. El motor incluye fases de reflexión, espejo y agua y recursos de pintura de vehículos, pero todavía no se ha demostrado un punto que permita insertar un pase SSR directamente.

## Probe nativo BOTDER
Archivo fuente: `native/botder_render_probe.cpp`.

La APK de probe carga `libbotder_render.so` después de que `NSEngine.openiv()` haya cargado e161/e173 y antes de iniciar la NativeActivity. La biblioteca localiza el ELF cargado bajo `files/ns/e161/` o `files/ns/e173/` y modifica las entradas PLT/GOT del motor para interceptar:
- `vkCreateShaderModule`: captura los módulos SPIR-V únicos.
- `vkCreateGraphicsPipelines`: relaciona pipelines, render passes, módulos, etapas y entry points.

Límites de seguridad del probe:
- Máximo 1.024 módulos y 64 MiB de datos capturados.
- Cada módulo debe ser SPIR-V válido por firma y tamaño razonable.
- No cambia shaders ni altera la salida de renderizado.
- Si no puede instalar los hooks, registra el fallo y deja que el juego continúe.

Archivos de captura:
- `shader_*.spv`: módulos SPIR-V.
- `shader_modules.tsv`: hash, tamaño y archivo.
- `shader_handles.tsv`: handle Vulkan y hash.
- `pipeline_stages.tsv`: pipeline, render pass, módulo, etapa y entry point.
- `pipeline_shader_hashes.tsv`: pipeline y hash del shader.

## Construcción verificada
Workflow: `.github/workflows/botder-render-probe-build.yml`.
Run: `49042918252`.
Artifact: `BOTDER-Render-Probe`.
APK SHA-256: `9d5b893d8ce90f13c735dd133c782e19b052c1a895d0778fa9531f32d2825de7`.
La firma es privada y nueva. Esta build es un probe de captura, no el mod visual final.

## Siguiente fase de renderizado
1. Analizar los SPIR-V y las relaciones de pipeline capturadas en ejecución.
2. Identificar de forma inequívoca los shaders de pintura de vehículos y sus texturas/constantes de reflexión.
3. Probar primero un aumento controlado de reflejo especular/cubemap que conserve el albedo y el color de la pintura.
4. Si la información de profundidad/color y los objetivos de render lo permiten, implementar SSR como pase separado y en resolución escalada; limitarlo a superficies adecuadas.
5. Añadir perfiles BOTDER MEDIUM/HIGH sólo cuando cada parámetro tenga un consumidor real en el renderer.

No declarar ray tracing por hardware ni SSR funcional hasta validar la extensión, los recursos y la ejecución en el dispositivo. El objetivo visual es una carrocería muy reflectante pero pigmentada, no cromada, con el menor coste de GPU posible.
