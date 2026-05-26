#include <windows.h>
#include <GL/gl.h>
#include <string>
#include <fstream>
#include <sstream>
#include <stdio.h>

// ── OpenGL function pointers (no GLEW needed) ──
typedef GLuint(APIENTRY *PFNGLCREATESHADERPROC)(GLenum);
typedef void(APIENTRY *PFNGLSHADERSOURCEPROC)(GLuint, GLsizei, const char **, const GLint *);
typedef void(APIENTRY *PFNGLCOMPILESHADERPROC)(GLuint);
typedef GLuint(APIENTRY *PFNGLCREATEPROGRAMPROC)(void);
typedef void(APIENTRY *PFNGLATTACHSHADERPROC)(GLuint, GLuint);
typedef void(APIENTRY *PFNGLLINKPROGRAMPROC)(GLuint);
typedef void(APIENTRY *PFNGLUSEPROGRAMPROC)(GLuint);
typedef GLint(APIENTRY *PFNGLGETUNIFORMLOCATIONPROC)(GLuint, const char *);
typedef void(APIENTRY *PFNGLUNIFORM1FPROC)(GLint, GLfloat);
typedef void(APIENTRY *PFNGLUNIFORM2FPROC)(GLint, GLfloat, GLfloat);
typedef void(APIENTRY *PFNGLGETSHADERIVPROC)(GLuint, GLenum, GLint *);
typedef void(APIENTRY *PFNGLGETSHADERINFOLOGPROC)(GLuint, GLsizei, GLsizei *, char *);
typedef void(APIENTRY *PFNGLDELETESHADERPROC)(GLuint);

PFNGLCREATESHADERPROC glCreateShader;
PFNGLSHADERSOURCEPROC glShaderSource;
PFNGLCOMPILESHADERPROC glCompileShader;
PFNGLCREATEPROGRAMPROC glCreateProgram;
PFNGLATTACHSHADERPROC glAttachShader;
PFNGLLINKPROGRAMPROC glLinkProgram;
PFNGLUSEPROGRAMPROC glUseProgram;
PFNGLGETUNIFORMLOCATIONPROC glGetUniformLocation;
PFNGLUNIFORM1FPROC glUniform1f;
PFNGLUNIFORM2FPROC glUniform2f;
PFNGLGETSHADERIVPROC glGetShaderiv;
PFNGLGETSHADERINFOLOGPROC glGetShaderInfoLog;
PFNGLDELETESHADERPROC glDeleteShader;

void loadGLFunctions()
{
#define LOAD(type, name) name = (type)wglGetProcAddress(#name)
    LOAD(PFNGLCREATESHADERPROC, glCreateShader);
    LOAD(PFNGLSHADERSOURCEPROC, glShaderSource);
    LOAD(PFNGLCOMPILESHADERPROC, glCompileShader);
    LOAD(PFNGLCREATEPROGRAMPROC, glCreateProgram);
    LOAD(PFNGLATTACHSHADERPROC, glAttachShader);
    LOAD(PFNGLLINKPROGRAMPROC, glLinkProgram);
    LOAD(PFNGLUSEPROGRAMPROC, glUseProgram);
    LOAD(PFNGLGETUNIFORMLOCATIONPROC, glGetUniformLocation);
    LOAD(PFNGLUNIFORM1FPROC, glUniform1f);
    LOAD(PFNGLUNIFORM2FPROC, glUniform2f);
    LOAD(PFNGLGETSHADERIVPROC, glGetShaderiv);
    LOAD(PFNGLGETSHADERINFOLOGPROC, glGetShaderInfoLog);
    LOAD(PFNGLDELETESHADERPROC, glDeleteShader);
#undef LOAD
}

// ── shader sources ──
const char *VERT_SRC = R"(
void main() {
    const vec2 pos[4] = vec2[4](
        vec2(-1,-1), vec2(1,-1), vec2(-1,1), vec2(1,1)
    );
    gl_Position = vec4(pos[gl_VertexID], 0.0, 1.0);
}
)";

const char *FRAG_HEADER = R"(
#version 130
uniform float iTime;
uniform vec2  iResolution;
)";

const char *FRAG_FOOTER = R"(
void main() {
    vec4 col;
    mainImage(col, gl_FragCoord.xy);
    gl_FragColor = col;
}
)";

const char *DEFAULT_FRAG = R"(
void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 uv = fragCoord / iResolution.xy;
    vec3 col = vec3(uv.x, uv.y, abs(sin(iTime)));
    fragColor = vec4(col, 1.0);
}
)";

// ── globals ──
HDC g_hdc = nullptr;
HGLRC g_hglrc = nullptr;
GLuint g_program = 0;
DWORD g_startTime = 0;
int g_width = 0, g_height = 0;
std::string g_shaderPath = "shaders/default.glsl";
FILETIME g_lastWriteTime = {};

FILETIME getFileTime(const char *path)
{
    FILETIME ft = {};
    HANDLE h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ,
                           nullptr, OPEN_EXISTING, 0, nullptr);
    if (h != INVALID_HANDLE_VALUE)
    {
        GetFileTime(h, nullptr, nullptr, &ft);
        CloseHandle(h);
    }
    return ft;
}


// ── compile shader ──
GLuint compileShader(GLenum type, const char *src)
{
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok;
    glGetShaderiv(s, 0x8B81 /*GL_COMPILE_STATUS*/, &ok);
    if (!ok)
    {
        char log[512];
        glGetShaderInfoLog(s, 512, nullptr, log);
        MessageBoxA(nullptr, log, "Shader Error", MB_OK);
    }
    return s;
}

GLuint buildProgram(const char *fragUser)
{
    std::string fragSrc = std::string(FRAG_HEADER) + fragUser + FRAG_FOOTER;
    GLuint vert = compileShader(0x8B31 /*GL_VERTEX_SHADER*/, VERT_SRC);
    GLuint frag = compileShader(0x8B30 /*GL_FRAGMENT_SHADER*/, fragSrc.c_str());
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vert);
    glAttachShader(prog, frag);
    glLinkProgram(prog);
    glDeleteShader(vert);
    glDeleteShader(frag);
    return prog;
}

std::string loadFile(const char *path)
{
    std::ifstream f(path);
    if (!f.is_open())
        return "";
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

void checkHotReload()
{
    FILETIME ft = getFileTime(g_shaderPath.c_str());
    if (CompareFileTime(&ft, &g_lastWriteTime) != 0)
    {
        g_lastWriteTime = ft;
        std::string frag = loadFile(g_shaderPath.c_str());
        if (!frag.empty())
        {
            GLuint newProg = buildProgram(frag.c_str());
            if (newProg)
            {
                g_program = newProg;
            }
        }
    }
}

// ── render ──
void render()
{
    if (!g_program)
        return;
    float t = (GetTickCount() - g_startTime) / 1000.0f;
    glViewport(0, 0, g_width, g_height);
    glUseProgram(g_program);
    glUniform1f(glGetUniformLocation(g_program, "iTime"), t);
    glUniform2f(glGetUniformLocation(g_program, "iResolution"),
                (float)g_width, (float)g_height);
    glDrawArrays(0x0005 /*GL_TRIANGLE_STRIP*/, 0, 4);
    SwapBuffers(g_hdc);
}

// ── window proc ──
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_SIZE:
        g_width = LOWORD(lp);
        g_height = HIWORD(lp);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

// ── entry point ──
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow)
{
    // register window class
    WNDCLASS wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"ShaderWallpaper";
    wc.style = CS_OWNDC;
    RegisterClass(&wc);

    // create window
    HWND hwnd = CreateWindowEx(
        0, L"ShaderWallpaper", L"Shader Wallpaper",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, 1280, 720,
        nullptr, nullptr, hInstance, nullptr);

    // setup OpenGL
    g_hdc = GetDC(hwnd);
    PIXELFORMATDESCRIPTOR pfd = {};
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cDepthBits = 24;
    SetPixelFormat(g_hdc, ChoosePixelFormat(g_hdc, &pfd), &pfd);
    g_hglrc = wglCreateContext(g_hdc);
    wglMakeCurrent(g_hdc, g_hglrc);

    loadGLFunctions();

    // load shader from file
    std::string frag = loadFile(g_shaderPath.c_str());
    if (frag.empty())
        frag = DEFAULT_FRAG; // fallback if file missing
    g_program = buildProgram(frag.c_str());
    g_lastWriteTime = getFileTime(g_shaderPath.c_str());
    g_startTime = GetTickCount();
    g_width = 1280;
    g_height = 720;

    // message loop
    MSG msg = {};
    while (true)
    {
        while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
                goto done;
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        checkHotReload();
        render();
        Sleep(16);
    }
done:
    return 0;
}