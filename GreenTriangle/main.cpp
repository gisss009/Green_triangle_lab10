#include <GL/glew.h>
#include <SFML/OpenGL.hpp>
#include <SFML/Window.hpp>

#include <iostream>
#include <optional>
#include <vector>

// ID шейдерной программы
GLuint Program;
// ID атрибута
GLint Attrib_vertex;
// ID VBO
GLuint VBO;

struct Vertex
{
    GLfloat x;
    GLfloat y;
};

const char* VertexShaderSource = R"(
    #version 330 core
    in vec2 coord;
    void main() {
        gl_Position = vec4(coord, 0.0, 1.0);
    }
)";

const char* FragShaderSource = R"(
    #version 330 core
    out vec4 color;
    void main() {
        color = vec4(0.0, 1.0, 0.0, 1.0);
    }
)";

const char* GLErrorString(GLenum err)
{
    switch (err)
    {
    case GL_INVALID_ENUM: return "GL_INVALID_ENUM";
    case GL_INVALID_VALUE: return "GL_INVALID_VALUE";
    case GL_INVALID_OPERATION: return "GL_INVALID_OPERATION";
    case GL_STACK_OVERFLOW: return "GL_STACK_OVERFLOW";
    case GL_STACK_UNDERFLOW: return "GL_STACK_UNDERFLOW";
    case GL_OUT_OF_MEMORY: return "GL_OUT_OF_MEMORY";
    case GL_INVALID_FRAMEBUFFER_OPERATION: return "GL_INVALID_FRAMEBUFFER_OPERATION";
    default: return "unknown error";
    }
}

// Выводит все накопившиеся ошибки OpenGL; возвращает true, если ошибок не было
bool CheckOpenGLError(const char* where)
{
    bool ok = true;
    for (GLenum err = glGetError(); err != GL_NO_ERROR; err = glGetError())
    {
        std::cout << "OpenGL error in " << where << ": " << GLErrorString(err)
                  << " (0x" << std::hex << err << std::dec << ")" << std::endl;
        ok = false;
    }
    return ok;
}

void ShaderLog(unsigned int shader)
{
    int infologLen = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infologLen);
    if (infologLen > 1)
    {
        int charsWritten = 0;
        std::vector<char> infoLog(infologLen);
        glGetShaderInfoLog(shader, infologLen, &charsWritten, infoLog.data());
        std::cout << "InfoLog: " << infoLog.data() << std::endl;
    }
}

void ProgramLog(unsigned int program)
{
    int infologLen = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &infologLen);
    if (infologLen > 1)
    {
        int charsWritten = 0;
        std::vector<char> infoLog(infologLen);
        glGetProgramInfoLog(program, infologLen, &charsWritten, infoLog.data());
        std::cout << "Program InfoLog: " << infoLog.data() << std::endl;
    }
}

GLuint CompileShader(GLenum type, const char* source, const char* name)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    std::cout << name << " shader:" << std::endl;
    ShaderLog(shader);
    if (!compiled)
    {
        std::cout << "Failed to compile " << name << " shader" << std::endl;
        glDeleteShader(shader);
        return 0;
    }
    CheckOpenGLError("CompileShader");
    return shader;
}

void InitVBO()
{
    glGenBuffers(1, &VBO);
    Vertex triangle[3] = {
        { -1.0f, -1.0f },
        {  0.0f,  1.0f },
        {  1.0f, -1.0f },
    };
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(triangle), triangle, GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    CheckOpenGLError("InitVBO");
}

bool InitShader()
{
    GLuint vShader = CompileShader(GL_VERTEX_SHADER, VertexShaderSource, "Vertex");
    GLuint fShader = CompileShader(GL_FRAGMENT_SHADER, FragShaderSource, "Fragment");
    if (!vShader || !fShader)
        return false;

    Program = glCreateProgram();
    glAttachShader(Program, vShader);
    glAttachShader(Program, fShader);
    glLinkProgram(Program);

    // После линковки объекты шейдеров больше не нужны
    glDetachShader(Program, vShader);
    glDetachShader(Program, fShader);
    glDeleteShader(vShader);
    glDeleteShader(fShader);

    GLint linked = GL_FALSE;
    glGetProgramiv(Program, GL_LINK_STATUS, &linked);
    ProgramLog(Program);
    if (!linked)
    {
        std::cout << "Failed to link shader program" << std::endl;
        return false;
    }

    const char* attrName = "coord";
    Attrib_vertex = glGetAttribLocation(Program, attrName);
    if (Attrib_vertex == -1)
    {
        std::cout << "Could not bind attrib " << attrName << std::endl;
        return false;
    }

    return CheckOpenGLError("InitShader");
}

bool Init()
{
    if (!InitShader())
        return false;
    InitVBO();
    return true;
}

void Draw()
{
    glUseProgram(Program);
    glEnableVertexAttribArray(Attrib_vertex);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glVertexAttribPointer(Attrib_vertex, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    glDrawArrays(GL_TRIANGLES, 0, 3);

    glDisableVertexAttribArray(Attrib_vertex);
    glUseProgram(0);
    CheckOpenGLError("Draw");
}

void ReleaseShader()
{
    glUseProgram(0);
    glDeleteProgram(Program);
}

void ReleaseVBO()
{
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glDeleteBuffers(1, &VBO);
}

void Release()
{
    ReleaseShader();
    ReleaseVBO();
}

int main()
{
    sf::ContextSettings settings;
    settings.depthBits = 24;
    settings.majorVersion = 3;
    settings.minorVersion = 3;

    sf::Window window(sf::VideoMode({ 600, 600 }), "Green triangle", sf::Style::Default, sf::State::Windowed, settings);
    window.setVerticalSyncEnabled(true);
    if (!window.setActive(true))
    {
        std::cout << "Failed to activate OpenGL context" << std::endl;
        return 1;
    }

    glewExperimental = GL_TRUE;
    GLenum glewStatus = glewInit();
    if (glewStatus != GLEW_OK)
    {
        std::cout << "GLEW init error: " << glewGetErrorString(glewStatus) << std::endl;
        return 1;
    }
    // glewInit может оставить ложную GL_INVALID_ENUM — сбрасываем её
    while (glGetError() != GL_NO_ERROR) {}

    std::cout << "OpenGL " << glGetString(GL_VERSION) << ", GLSL "
              << glGetString(GL_SHADING_LANGUAGE_VERSION) << std::endl;

    if (!Init())
    {
        Release();
        return 1;
    }

    bool running = true;
    while (running)
    {
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                running = false;
            else if (const auto* resized = event->getIf<sf::Event::Resized>())
                glViewport(0, 0, resized->size.x, resized->size.y);
        }
        if (!running)
            break;

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        Draw();

        window.display();
    }

    // Ресурсы удаляем, пока OpenGL-контекст окна ещё жив
    Release();
    window.close();
    return 0;
}
