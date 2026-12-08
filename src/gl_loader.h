#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <cstddef>
#include <cstdint>

// Minimal OpenGL 3.3 Core + WGL extension loader (zero external dependencies)
typedef char GLchar;
typedef ptrdiff_t GLsizeiptr;
typedef ptrdiff_t GLintptr;

#define GL_FRAGMENT_SHADER                0x8B30
#define GL_VERTEX_SHADER                  0x8B31
#define GL_COMPILE_STATUS                 0x8B81
#define GL_LINK_STATUS                    0x8B82
#define GL_ARRAY_BUFFER                   0x8892
#define GL_ELEMENT_ARRAY_BUFFER           0x8893
#define GL_STATIC_DRAW                    0x88E4
#define GL_STREAM_DRAW                    0x88E0
#define GL_TEXTURE0                       0x84C0
#define GL_CLAMP_TO_EDGE                  0x812F
#define GL_FRAMEBUFFER                    0x8D40
#define GL_COLOR_ATTACHMENT0              0x8CE0
#define GL_HALF_FLOAT                     0x140B
#define GL_RGBA16F                        0x881A
#define GL_RG16F                          0x822F
#define GL_RG32F                          0x8230
#define GL_R16F                           0x822D
#define GL_RG                             0x8227
#define GL_FUNC_ADD                       0x8006

// WGL extension constants
#define WGL_DRAW_TO_WINDOW_ARB            0x2001
#define WGL_SUPPORT_OPENGL_ARB            0x2010
#define WGL_DOUBLE_BUFFER_ARB             0x2011
#define WGL_PIXEL_TYPE_ARB                0x2013
#define WGL_ACCELERATION_ARB              0x2003
#define WGL_FULL_ACCELERATION_ARB         0x2027
#define WGL_TYPE_RGBA_ARB                 0x202B
#define WGL_COLOR_BITS_ARB                0x2014
#define WGL_RED_BITS_ARB                  0x2015
#define WGL_GREEN_BITS_ARB                0x2017
#define WGL_BLUE_BITS_ARB                 0x2019
#define WGL_ALPHA_BITS_ARB                0x201B
#define WGL_DEPTH_BITS_ARB                0x2022
#define WGL_STENCIL_BITS_ARB              0x2023
#define WGL_CONTEXT_MAJOR_VERSION_ARB     0x2091
#define WGL_CONTEXT_MINOR_VERSION_ARB     0x2092
#define WGL_CONTEXT_PROFILE_MASK_ARB      0x9126
#define WGL_CONTEXT_CORE_PROFILE_BIT_ARB  0x00000001

typedef BOOL (WINAPI *PFNWGLCHOOSEPIXELFORMATARBPROC)(HDC, const int*, const FLOAT*, UINT, int*, UINT*);
typedef HGLRC (WINAPI *PFNWGLCREATECONTEXTATTRIBSARBPROC)(HDC, HGLRC, const int*);
typedef BOOL (WINAPI *PFNWGLSWAPINTERVALEXTPROC)(int);

typedef GLuint (APIENTRY *PFNGLCREATESHADERPROC)(GLenum);
typedef void   (APIENTRY *PFNGLSHADERSOURCEPROC)(GLuint, GLsizei, const GLchar* const*, const GLint*);
typedef void   (APIENTRY *PFNGLCOMPILESHADERPROC)(GLuint);
typedef void   (APIENTRY *PFNGLGETSHADERIVPROC)(GLuint, GLenum, GLint*);
typedef void   (APIENTRY *PFNGLGETSHADERINFOLOGPROC)(GLuint, GLsizei, GLsizei*, GLchar*);
typedef void   (APIENTRY *PFNGLDELETESHADERPROC)(GLuint);
typedef GLuint (APIENTRY *PFNGLCREATEPROGRAMPROC)(void);
typedef void   (APIENTRY *PFNGLATTACHSHADERPROC)(GLuint, GLuint);
typedef void   (APIENTRY *PFNGLBINDATTRIBLOCATIONPROC)(GLuint, GLuint, const GLchar*);
typedef void   (APIENTRY *PFNGLLINKPROGRAMPROC)(GLuint);
typedef void   (APIENTRY *PFNGLGETPROGRAMIVPROC)(GLuint, GLenum, GLint*);
typedef void   (APIENTRY *PFNGLGETPROGRAMINFOLOGPROC)(GLuint, GLsizei, GLsizei*, GLchar*);
typedef void   (APIENTRY *PFNGLUSEPROGRAMPROC)(GLuint);
typedef GLint  (APIENTRY *PFNGLGETUNIFORMLOCATIONPROC)(GLuint, const GLchar*);
typedef void   (APIENTRY *PFNGLUNIFORM1IPROC)(GLint, GLint);
typedef void   (APIENTRY *PFNGLUNIFORM1FPROC)(GLint, GLfloat);
typedef void   (APIENTRY *PFNGLUNIFORM2FPROC)(GLint, GLfloat, GLfloat);
typedef void   (APIENTRY *PFNGLUNIFORM3FPROC)(GLint, GLfloat, GLfloat, GLfloat);
typedef void   (APIENTRY *PFNGLUNIFORM4FVPROC)(GLint, GLsizei, const GLfloat*);
typedef void   (APIENTRY *PFNGLGENVERTEXARRAYSPROC)(GLsizei, GLuint*);
typedef void   (APIENTRY *PFNGLBINDVERTEXARRAYPROC)(GLuint);
typedef void   (APIENTRY *PFNGLGENBUFFERSPROC)(GLsizei, GLuint*);
typedef void   (APIENTRY *PFNGLBINDBUFFERPROC)(GLenum, GLuint);
typedef void   (APIENTRY *PFNGLBUFFERDATAPROC)(GLenum, GLsizeiptr, const void*, GLenum);
typedef void   (APIENTRY *PFNGLBUFFERSUBDATAPROC)(GLenum, GLintptr, GLsizeiptr, const void*);
typedef void   (APIENTRY *PFNGLVERTEXATTRIBPOINTERPROC)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*);
typedef void   (APIENTRY *PFNGLENABLEVERTEXATTRIBARRAYPROC)(GLuint);
typedef void   (APIENTRY *PFNGLVERTEXATTRIBDIVISORPROC)(GLuint, GLuint);
typedef void   (APIENTRY *PFNGLDRAWARRAYSINSTANCEDPROC)(GLenum, GLint, GLsizei, GLsizei);
typedef void   (APIENTRY *PFNGLACTIVETEXTUREPROC)(GLenum);
typedef void   (APIENTRY *PFNGLGENFRAMEBUFFERSPROC)(GLsizei, GLuint*);
typedef void   (APIENTRY *PFNGLBINDFRAMEBUFFERPROC)(GLenum, GLuint);
typedef void   (APIENTRY *PFNGLFRAMEBUFFERTEXTURE2DPROC)(GLenum, GLenum, GLenum, GLuint, GLint);
typedef void   (APIENTRY *PFNGLDELETEFRAMEBUFFERSPROC)(GLsizei, const GLuint*);
typedef void   (APIENTRY *PFNGLBLENDFUNCSEPARATEPROC)(GLenum, GLenum, GLenum, GLenum);

struct GLFuncs {
    PFNWGLCHOOSEPIXELFORMATARBPROC    wglChoosePixelFormatARB = nullptr;
    PFNWGLCREATECONTEXTATTRIBSARBPROC wglCreateContextAttribsARB = nullptr;
    PFNWGLSWAPINTERVALEXTPROC         wglSwapIntervalEXT = nullptr;

    PFNGLCREATESHADERPROC             CreateShader = nullptr;
    PFNGLSHADERSOURCEPROC             ShaderSource = nullptr;
    PFNGLCOMPILESHADERPROC            CompileShader = nullptr;
    PFNGLGETSHADERIVPROC              GetShaderiv = nullptr;
    PFNGLGETSHADERINFOLOGPROC         GetShaderInfoLog = nullptr;
    PFNGLDELETESHADERPROC             DeleteShader = nullptr;
    PFNGLCREATEPROGRAMPROC            CreateProgram = nullptr;
    PFNGLATTACHSHADERPROC             AttachShader = nullptr;
    PFNGLBINDATTRIBLOCATIONPROC       BindAttribLocation = nullptr;
    PFNGLLINKPROGRAMPROC              LinkProgram = nullptr;
    PFNGLGETPROGRAMIVPROC             GetProgramiv = nullptr;
    PFNGLGETPROGRAMINFOLOGPROC        GetProgramInfoLog = nullptr;
    PFNGLUSEPROGRAMPROC               UseProgram = nullptr;
    PFNGLGETUNIFORMLOCATIONPROC       GetUniformLocation = nullptr;
    PFNGLUNIFORM1IPROC                Uniform1i = nullptr;
    PFNGLUNIFORM1FPROC                Uniform1f = nullptr;
    PFNGLUNIFORM2FPROC                Uniform2f = nullptr;
    PFNGLUNIFORM3FPROC                Uniform3f = nullptr;
    PFNGLUNIFORM4FVPROC               Uniform4fv = nullptr;
    PFNGLGENVERTEXARRAYSPROC          GenVertexArrays = nullptr;
    PFNGLBINDVERTEXARRAYPROC          BindVertexArray = nullptr;
    PFNGLGENBUFFERSPROC               GenBuffers = nullptr;
    PFNGLBINDBUFFERPROC               BindBuffer = nullptr;
    PFNGLBUFFERDATAPROC               BufferData = nullptr;
    PFNGLBUFFERSUBDATAPROC            BufferSubData = nullptr;
    PFNGLVERTEXATTRIBPOINTERPROC      VertexAttribPointer = nullptr;
    PFNGLENABLEVERTEXATTRIBARRAYPROC  EnableVertexAttribArray = nullptr;
    PFNGLVERTEXATTRIBDIVISORPROC      VertexAttribDivisor = nullptr;
    PFNGLDRAWARRAYSINSTANCEDPROC      DrawArraysInstanced = nullptr;
    PFNGLACTIVETEXTUREPROC            ActiveTexture = nullptr;
    PFNGLGENFRAMEBUFFERSPROC          GenFramebuffers = nullptr;
    PFNGLBINDFRAMEBUFFERPROC          BindFramebuffer = nullptr;
    PFNGLFRAMEBUFFERTEXTURE2DPROC     FramebufferTexture2D = nullptr;
    PFNGLDELETEFRAMEBUFFERSPROC       DeleteFramebuffers = nullptr;
    PFNGLBLENDFUNCSEPARATEPROC        BlendFuncSeparate = nullptr;

    static void* proc(const char* name) {
        void* p = (void*)wglGetProcAddress(name);
        if (!p || p == (void*)1 || p == (void*)2 || p == (void*)3 || p == (void*)-1) {
            static HMODULE glmod = GetModuleHandleA("opengl32.dll");
            p = (void*)GetProcAddress(glmod, name);
        }
        return p;
    }

    bool loadWgl() {
        wglChoosePixelFormatARB    = (PFNWGLCHOOSEPIXELFORMATARBPROC)proc("wglChoosePixelFormatARB");
        wglCreateContextAttribsARB = (PFNWGLCREATECONTEXTATTRIBSARBPROC)proc("wglCreateContextAttribsARB");
        wglSwapIntervalEXT         = (PFNWGLSWAPINTERVALEXTPROC)proc("wglSwapIntervalEXT");
        return wglChoosePixelFormatARB && wglCreateContextAttribsARB;
    }

    bool loadGL() {
        #define LOAD(fn, type, name) fn = (type)proc(name); if (!fn) return false;
        LOAD(CreateShader,            PFNGLCREATESHADERPROC,            "glCreateShader")
        LOAD(ShaderSource,            PFNGLSHADERSOURCEPROC,            "glShaderSource")
        LOAD(CompileShader,           PFNGLCOMPILESHADERPROC,           "glCompileShader")
        LOAD(GetShaderiv,             PFNGLGETSHADERIVPROC,             "glGetShaderiv")
        LOAD(GetShaderInfoLog,        PFNGLGETSHADERINFOLOGPROC,        "glGetShaderInfoLog")
        LOAD(DeleteShader,            PFNGLDELETESHADERPROC,            "glDeleteShader")
        LOAD(CreateProgram,           PFNGLCREATEPROGRAMPROC,           "glCreateProgram")
        LOAD(AttachShader,            PFNGLATTACHSHADERPROC,            "glAttachShader")
        LOAD(BindAttribLocation,      PFNGLBINDATTRIBLOCATIONPROC,      "glBindAttribLocation")
        LOAD(LinkProgram,             PFNGLLINKPROGRAMPROC,             "glLinkProgram")
        LOAD(GetProgramiv,            PFNGLGETPROGRAMIVPROC,            "glGetProgramiv")
        LOAD(GetProgramInfoLog,       PFNGLGETPROGRAMINFOLOGPROC,       "glGetProgramInfoLog")
        LOAD(UseProgram,              PFNGLUSEPROGRAMPROC,              "glUseProgram")
        LOAD(GetUniformLocation,      PFNGLGETUNIFORMLOCATIONPROC,      "glGetUniformLocation")
        LOAD(Uniform1i,               PFNGLUNIFORM1IPROC,               "glUniform1i")
        LOAD(Uniform1f,               PFNGLUNIFORM1FPROC,               "glUniform1f")
        LOAD(Uniform2f,               PFNGLUNIFORM2FPROC,               "glUniform2f")
        LOAD(Uniform3f,               PFNGLUNIFORM3FPROC,               "glUniform3f")
        LOAD(Uniform4fv,              PFNGLUNIFORM4FVPROC,              "glUniform4fv")
        LOAD(GenVertexArrays,         PFNGLGENVERTEXARRAYSPROC,         "glGenVertexArrays")
        LOAD(BindVertexArray,         PFNGLBINDVERTEXARRAYPROC,         "glBindVertexArray")
        LOAD(GenBuffers,              PFNGLGENBUFFERSPROC,              "glGenBuffers")
        LOAD(BindBuffer,              PFNGLBINDBUFFERPROC,              "glBindBuffer")
        LOAD(BufferData,              PFNGLBUFFERDATAPROC,              "glBufferData")
        LOAD(BufferSubData,           PFNGLBUFFERSUBDATAPROC,           "glBufferSubData")
        LOAD(VertexAttribPointer,     PFNGLVERTEXATTRIBPOINTERPROC,     "glVertexAttribPointer")
        LOAD(EnableVertexAttribArray, PFNGLENABLEVERTEXATTRIBARRAYPROC, "glEnableVertexAttribArray")
        LOAD(VertexAttribDivisor,     PFNGLVERTEXATTRIBDIVISORPROC,     "glVertexAttribDivisor")
        LOAD(DrawArraysInstanced,     PFNGLDRAWARRAYSINSTANCEDPROC,     "glDrawArraysInstanced")
        LOAD(ActiveTexture,           PFNGLACTIVETEXTUREPROC,           "glActiveTexture")
        LOAD(GenFramebuffers,         PFNGLGENFRAMEBUFFERSPROC,         "glGenFramebuffers")
        LOAD(BindFramebuffer,         PFNGLBINDFRAMEBUFFERPROC,         "glBindFramebuffer")
        LOAD(FramebufferTexture2D,    PFNGLFRAMEBUFFERTEXTURE2DPROC,    "glFramebufferTexture2D")
        LOAD(DeleteFramebuffers,      PFNGLDELETEFRAMEBUFFERSPROC,      "glDeleteFramebuffers")
        LOAD(BlendFuncSeparate,       PFNGLBLENDFUNCSEPARATEPROC,       "glBlendFuncSeparate")
        #undef LOAD
        return true;
    }
};

inline GLFuncs G;
