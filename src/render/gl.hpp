#pragma once
#include <GL/glcorearb.h>
#include <SDL3/SDL.h>
#define GL_LIST(X)                                                                                                     \
    X(PFNGLGETSTRINGPROC, glGetString)                                                                                 \
    X(PFNGLGETERRORPROC, glGetError)                                                                                   \
    X(PFNGLVIEWPORTPROC, glViewport)                                                                                   \
    X(PFNGLCLEARPROC, glClear)                                                                                         \
    X(PFNGLCLEARCOLORPROC, glClearColor)                                                                               \
    X(PFNGLENABLEPROC, glEnable)                                                                                       \
    X(PFNGLDISABLEPROC, glDisable)                                                                                     \
    X(PFNGLDEPTHMASKPROC, glDepthMask)                                                                                 \
    X(PFNGLDEPTHFUNCPROC, glDepthFunc)                                                                                 \
    X(PFNGLBLENDFUNCPROC, glBlendFunc)                                                                                 \
    X(PFNGLPOLYGONOFFSETPROC, glPolygonOffset)                                                                         \
    X(PFNGLREADPIXELSPROC, glReadPixels) X(PFNGLPIXELSTOREIPROC, glPixelStorei) X(PFNGLFINISHPROC, glFinish)           \
        X(PFNGLGENTEXTURESPROC, glGenTextures) X(PFNGLBINDTEXTUREPROC, glBindTexture)                                  \
            X(PFNGLTEXIMAGE2DPROC, glTexImage2D) X(PFNGLTEXPARAMETERIPROC, glTexParameteri) X(                         \
                PFNGLGENERATEMIPMAPPROC, glGenerateMipmap) X(PFNGLACTIVETEXTUREPROC, glActiveTexture)                  \
                X(PFNGLGENBUFFERSPROC, glGenBuffers) X(PFNGLBINDBUFFERPROC, glBindBuffer) X(                           \
                    PFNGLBUFFERDATAPROC, glBufferData) X(PFNGLBUFFERSUBDATAPROC, glBufferSubData)                      \
                    X(PFNGLGENVERTEXARRAYSPROC, glGenVertexArrays) X(PFNGLBINDVERTEXARRAYPROC, glBindVertexArray) X(   \
                        PFNGLENABLEVERTEXATTRIBARRAYPROC, glEnableVertexAttribArray)                                   \
                        X(PFNGLVERTEXATTRIBPOINTERPROC, glVertexAttribPointer) X(PFNGLDRAWARRAYSPROC, glDrawArrays) X( \
                            PFNGLDRAWELEMENTSPROC, glDrawElements) X(PFNGLCREATESHADERPROC, glCreateShader)            \
                            X(PFNGLSHADERSOURCEPROC, glShaderSource) X(PFNGLCOMPILESHADERPROC, glCompileShader) X(     \
                                PFNGLGETSHADERIVPROC, glGetShaderiv) X(PFNGLGETSHADERINFOLOGPROC, glGetShaderInfoLog)  \
                                X(PFNGLCREATEPROGRAMPROC, glCreateProgram) X(PFNGLATTACHSHADERPROC, glAttachShader)    \
                                    X(PFNGLLINKPROGRAMPROC, glLinkProgram) X(PFNGLGETPROGRAMIVPROC, glGetProgramiv)    \
                                        X(PFNGLGETPROGRAMINFOLOGPROC, glGetProgramInfoLog) X(PFNGLUSEPROGRAMPROC,      \
                                                                                             glUseProgram)             \
                                            X(PFNGLGETUNIFORMLOCATIONPROC, glGetUniformLocation) X(                    \
                                                PFNGLUNIFORM1IPROC, glUniform1i) X(PFNGLUNIFORM1FPROC, glUniform1f)    \
                                                X(PFNGLUNIFORM2FPROC, glUniform2f) X(PFNGLUNIFORM3FPROC, glUniform3f)  \
                                                    X(PFNGLUNIFORM4FPROC, glUniform4f)                                 \
                                                        X(PFNGLUNIFORMMATRIX4FVPROC, glUniformMatrix4fv)               \
                                                            X(PFNGLUNIFORM4FVPROC, glUniform4fv)                       \
                                                                X(PFNGLUNIFORM3FVPROC, glUniform3fv)                   \
                                                                    X(PFNGLTEXIMAGE3DPROC, glTexImage3D)               \
                                                                        X(PFNGLTEXSUBIMAGE2DPROC, glTexSubImage2D)     \
                                                                            X(PFNGLDELETEBUFFERSPROC, glDeleteBuffers) \
                                                                                X(PFNGLDELETEVERTEXARRAYSPROC,         \
                                                                                  glDeleteVertexArrays)
#define X(T, n) inline T n = nullptr;
GL_LIST(X)
#undef X
inline bool loadGl() {
    bool ok = true;
#define X(T, n)                                         \
    n = reinterpret_cast<T>(SDL_GL_GetProcAddress(#n)); \
    ok = ok && n;
    GL_LIST(X)
#undef X
    return ok;
}
