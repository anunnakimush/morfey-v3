#version 330 core

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

out vec4 FragColor;

void main() {
    // Simple directional lighting
    vec3 lightDir = normalize(vec3(1.0, 1.0, 1.0));
    vec3 normal = normalize(Normal);
    
    // Diffuse lighting
    float diff = max(dot(normal, lightDir), 0.0);
    
    // Base color (blue-ish)
    vec3 baseColor = vec3(0.3, 0.5, 0.8);
    
    // Ambient + diffuse
    vec3 ambient = 0.3 * baseColor;
    vec3 diffuse = 0.7 * diff * baseColor;
    
    vec3 finalColor = ambient + diffuse;
    
    FragColor = vec4(finalColor, 1.0);
}
