#version 410 core

layout(location = 0) in vec3 in_Position;
layout(location = 1) in vec3 in_Normal;
layout(location = 2) in vec2 in_TexCoord;

out vec4 normal;
out vec4 lightDir;
out vec4 worldPosition;
out vec2 texCoord;

uniform mat4 projMatrix, viewMatrix, modelMatrix, normalMatrix;
uniform vec4 lightPosWorld;
uniform vec4 lightPosWorld2;

void main(void)
{
  normal = normalize(normalMatrix * vec4(in_Normal, 0.0));

  vec4 vertexWorldPos = modelMatrix * vec4(in_Position, 1.0);
  worldPosition = vertexWorldPos;
  lightDir = normalize(lightPosWorld - vertexWorldPos);
  texCoord = in_TexCoord;

  gl_Position = projMatrix * viewMatrix * vertexWorldPos;
}
