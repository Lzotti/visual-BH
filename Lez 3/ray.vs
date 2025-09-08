#version 460 core
layout (location = 0) in vec3 aPos;

uniform vec2 offset;

void main()
{
    vec3 Pos = aPos;
    Pos.x = Pos.x + offset.x;
    Pos.y = Pos.y + offset.y;
    gl_Position = vec4(Pos, 1.0);
}