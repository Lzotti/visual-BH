#version 460 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aColor;

out vec3 ourColor;
out vec3 Pos;

uniform float Xoffset;

void main()
{
    Pos = aPos;
    Pos.x = Pos.x + Xoffset;
    gl_Position = vec4(Pos, 1.0);
    ourColor = aColor;
    
}