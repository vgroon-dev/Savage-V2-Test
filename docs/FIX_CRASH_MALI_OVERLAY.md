# SIGABRT Mali-G52 en el overlay (build 97)

Reporte: TECNO LF7, Android 12, Mali-G52 r32p1, GLThread 524, 784 s.
`FORTIFY: pthread_mutex_lock called on a destroyed mutex` dentro de
`libGLES_mali.so+0x17f2ed0`. Es un aborto del driver, no una prueba de
que un mutex de Gatyo haya sido destruido. La memoria disponible no demuestra
un OOM y no hay evidencia que permita culpar a un modulo concreto.

La reconstruccion sin strip ubica los offsets del escaneo de pila cerca de
`ImGui_ImplOpenGL3_RenderDrawData` y `Platform2_step`. No sustituye simbolos
exactos del APK original: hay cambios locales y el layout puede variar; ademas
el escaneo puede contener direcciones antiguas, no solo llamadas activas.

El backend compilado es `ImGui/backends/imgui_impl_opengl3.cpp` (Android.mk y
build_native.sh). Reutilizaba los mismos buffers con glBufferSubData; solo
reservaba almacenamiento al crecer. Se cambia por glBufferData con los datos
para cada lista, siguiendo el revert de upstream del 2022-11-09 por problemas
de corrupcion de drivers:
https://github.com/ocornut/imgui/issues/4468
La otra copia del backend, fuera de backends/, ya usa glBufferData.

Esto elimina una ruta conocida problematica, pero requiere confirmar en el
TECNO: mantener los mismos modulos durante al menos 20 minutos, repetir varias
sesiones, abrir/cerrar el menu y alternar entre segundo plano y juego. Revisar
crashes y tiempos del overlay. Compilar no demuestra la solucion en Mali.

Hallazgo independiente: Platform2.onDetachedFromWindow llama imgui_Shutdown
sobre UI despues de detener GLThread. Su ciclo de vida necesita una revision
propia que contemple perdida de contexto y texturas del HUD; no se atribuye
este crash a ese cierre sin evidencia de detach en el reporte.
