// Stubs de Gatyo para probar shaders_gatyo.h en el host (EGL surfaceless +
// GLES 3 de Mesa). Los usan test_shaders.cpp y shaders_gallery.cpp.
#pragma once
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include <mutex>
#include <atomic>
#include <algorithm>
#include <chrono>
#include <dlfcn.h>
#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "glm/gtc/type_ptr.hpp"
// --- stubs de Gatyo ---
#define ANDROID_LOG_INFO 4
#define ANDROID_LOG_WARN 5
#define ANDROID_LOG_ERROR 6
#define __android_log_print(prio, tag, ...) (printf("[log] " __VA_ARGS__), printf("\n"))
#define OBFUSCATE(s) (s)
template <class T> static T ImClamp(T v, T a, T b) { return v < a ? a : v > b ? b : v; }
template <class T> static T ImMin(T a, T b) { return a < b ? a : b; }
template <class T> static T ImMax(T a, T b) { return a > b ? a : b; }
static double g_fakeNow = 100.0;
static double GatyoNow() { return g_fakeNow; }
static void* handle = nullptr;
static int DobbyHook(void* address, void*, void** origin) { *origin = address; return 0; }  // "engancha" sin parchear
bool panic = false, shaders = true; int uiLang = 0;
struct { bool inWorld = true; } g_visuals;
enum MsType : uint8_t { MS_BOOL, MS_INT, MS_FLOAT, MS_ENUM, MS_COLOR, MS_LABEL };
struct MsItem { const char* key; int t; void* p; };
static MsItem MsBool(const char* k, bool* p, const char*, const char* = 0, bool (*)() = 0) { return {k, 0, p}; }
static MsItem MsEnum(const char* k, int* p, const char*, const char*, const char* = 0, bool (*)() = 0) { return {k, 0, p}; }
static MsItem MsFloat(const char* k, float* p, float, float, const char*, const char*, const char* = 0, bool (*)() = 0) { return {k, 0, p}; }
static MsItem MsColor(const char* k, float* p, const char*, bool (*)() = 0) { return {k, 0, p}; }
static MsItem MsLabel(const char*, bool (*)() = 0) { return {0, 0, 0}; }
#define MS_REGISTER(...)
struct GaxV3 { float x, y, z; };
struct GaxBox { GaxV3 lower, upper; };
struct Actor { float sv[6]; GaxBox box; const float* getPosition() { return sv; } };
struct Mob : Actor {};
struct Player : Mob {};
struct LocalPlayer : Player {};
struct Level { std::vector<Mob*> list; std::vector<Mob*> getRuntimeActorList() { return list; } };
static bool GaxValid(Actor* a) { return a != nullptr; }
static GaxV3 GaxPos(Actor* a) { return {a->sv[0], a->sv[1], a->sv[2]}; }
static const GaxBox& GaxAABB(Actor* a) { return a->box; }
static bool AcIsCrystal(Actor*) { return false; }
void (*old_glDrawElementsInstanced)(unsigned int, int, unsigned int, const void*, int) = nullptr;
int (*old_glGetAttribLocation)(int, const char*) = nullptr;
#include "shaders_gatyo.h"
// --- fin stubs ---
static GLuint comp(GLenum t, const char* src) {
	GLuint s = glCreateShader(t); glShaderSource(s, 1, &src, 0); glCompileShader(s);
	GLint ok; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
	if (!ok) { char l[2048]; glGetShaderInfoLog(s, 2048, 0, l); printf("compile: %s\n", l); exit(1); }
	return s;
}
static GLuint mklink(const char* vs, const char* fs) {
	GLuint p = glCreateProgram(); glAttachShader(p, comp(GL_VERTEX_SHADER, vs)); glAttachShader(p, comp(GL_FRAGMENT_SHADER, fs));
	glLinkProgram(p); GLint ok; glGetProgramiv(p, GL_LINK_STATUS, &ok);
	if (!ok) { printf("link\n"); exit(1); }
	return p;
}
