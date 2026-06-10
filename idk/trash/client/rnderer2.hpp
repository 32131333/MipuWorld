#pragma once

#include <string>
#include <unordered_map>
#include <vector>
#include <algorithm>

#include <Corrade/Utility/Assert.h>
#include <Magnum/GL/AbstractShaderProgram.h>
#include <Magnum/GL/Attribute.h>
#include <Magnum/GL/DefaultFramebuffer.h>
#include <Magnum/GL/Mesh.h>
#include <Magnum/GL/Renderer.h>
#include <Magnum/GL/Shader.h>
#include <Magnum/GL/Texture.h>
#include <Magnum/GL/Version.h>
#include <Magnum/Math/Angle.h>
#include <Magnum/Math/Color.h>
#include <Magnum/Math/Matrix3.h>
#include <Magnum/Math/Matrix4.h>
#include <Magnum/MeshTools/Compile.h>
#include <Magnum/Primitives/Square.h>
#include <Magnum/Trade/MeshData.h>

using namespace Magnum::Math::Literals;

typedef std::unordered_map<std::string, std::vector<Magnum::GL::Mesh>>      MeshMap;
typedef std::unordered_map<std::string, std::vector<Magnum::GL::Texture2D>> TextureMap;

#include "../engine/structures/coords.hpp"
#include "../engine/structures/color.hpp"
#include "../engine/instance/Instance.hpp"

/* Глобальное состояние освещения */
float brightness     = 1.0f;
float ambientGlobalK = 0.0f;

struct SceneLightState {
    Magnum::Vector3 lightPosView;
    Magnum::Color3  lightColor;
    Magnum::Color3  hemiSky;
    Magnum::Color3  hemiGround;
    float           ambFloor;
    int             fogEnabled;
    Magnum::Color3  fogColor;
    float           fogStart;
    float           fogEnd;
};

static SceneLightState gLight{};

class WorldShader : public Magnum::GL::AbstractShaderProgram {
public:
    // 1. ТУТ: Четко задаем: 1 - Нормали (Vector3), 2 - Текстуры (Vector2)
    typedef Magnum::GL::Attribute<0, Magnum::Vector3> Position;
    typedef Magnum::GL::Attribute<2, Magnum::Vector3> Normal;       // Слот 1
    typedef Magnum::GL::Attribute<1, Magnum::Vector2> TextureCoord; // Слот 2

    explicit WorldShader(Magnum::NoCreateT) noexcept
        : Magnum::GL::AbstractShaderProgram{Magnum::NoCreate} {}

    explicit WorldShader() {
        static const char* VERT = R"GLSL(
#extension GL_ARB_explicit_attrib_location: require
layout(location = 0) in vec3 position;
layout(location = 2) in vec3 normal;       // ТУТ: Слот 1 принимает Нормали
layout(location = 1) in vec2 textureCoordinates; // ТУТ: Слот 2 принимает UV

uniform mat4 transformationMatrix;
uniform mat3 normalMatrix;
uniform mat3 worldNormalMatrix;
uniform mat4 projectionMatrix;

out vec3 v_viewPos;
out vec3 v_viewNormal;
out vec3 v_worldNormal;
out vec3 v_worldPosRel;
out vec2 v_uv;

void main() {
    vec4 vp      = transformationMatrix * vec4(position, 1.0);
    v_viewPos    = vp.xyz;
    v_viewNormal = normalMatrix      * normal;
    v_worldNormal= worldNormalMatrix * normal;
    v_worldPosRel= worldNormalMatrix * position;
    v_uv         = textureCoordinates;
    gl_Position  = projectionMatrix * vp;
}
)GLSL";

        static const char* FRAG = R"GLSL(
in vec3 v_viewPos;
in vec3 v_viewNormal;
in vec3 v_worldNormal;
in vec3 v_worldPosRel;
in vec2 v_uv;

uniform sampler2D diffuseTexture;
uniform vec4      diffuseColor;
uniform float shininess;
uniform float emissive;

uniform vec3  lightPosView;
uniform vec3  lightColor;
uniform float ambFloor;

uniform int   fogEnabled;
uniform vec3  fogColor;
uniform float fogStart;
uniform float fogEnd;

out vec4 fragColor;

void main() {
    vec3 n = normalize(v_viewNormal);
    vec3 wn = normalize(v_worldNormal);

    // Геометрическое восстановление, если нормали битые
    if (length(v_viewNormal) < 0.01) {
        n = normalize(cross(dFdx(v_viewPos), dFdy(v_viewPos)));
        wn = normalize(cross(dFdx(v_worldPosRel), dFdy(v_worldPosRel)));
        if (dot(n, -v_viewPos) < 0.0) { n = -n; wn = -wn; }
    }

    vec3 viewDir  = normalize(-v_viewPos);
    vec3 lightDir = normalize(lightPosView - v_viewPos);

    // МЯГКИЙ ДИФФУЗ (Half-Lambert): вместо max(dot, 0) используем смещение и масштабирование
    float dotNL = dot(n, lightDir);
    float diff = dotNL * 0.5 + 0.5; // Переводит диапазон [-1, 1] в [0, 1]
    diff = pow(diff, 2.0);          // Делает переход к тени еще более плавным

    // МЯГКИЙ EMBIENT: увеличиваем влияние полусферы для подсветки теней
    float hemi = wn.y * 0.5 + 0.5;
    float ambI = ambFloor + (hemi * 0.2); // Увеличено с 0.1 до 0.2

    // РИМ-ЛАЙТИНГ (Оставляем как у вас, он подчеркивает силуэт)
    float rim = pow(1.0 - max(dot(viewDir, n), 0.0), 4.0) * 0.08 * (1.0 - emissive);
    
    // МЯГКИЙ БЛИК: снижаем интенсивность (с 0.25 до 0.1) и размываем его
    vec3  halfDir = normalize(lightDir + viewDir);
    float softShininess = max(shininess * 0.5, 1.0); // Уменьшаем жесткость блика в два раза
    float spec    = pow(max(dot(n, halfDir), 0.0), softShininess);

    vec4 tex = texture(diffuseTexture, v_uv) * diffuseColor;

    // Смешиваем все компоненты (матовый свет + мягкий блик)
    vec3 lit = tex.rgb * (ambI + diff * lightColor + vec3(rim))
             + lightColor * spec * 0.1 * (1.0 - emissive); // Интенсивность блика снижена

    vec3 color = mix(lit, tex.rgb, clamp(emissive, 0.0, 1.0));

    if (fogEnabled != 0) {
        float dist      = length(v_viewPos);
        float fogFactor = clamp((fogEnd - dist) / (fogEnd - fogStart), 0.0, 1.0);
        color           = mix(fogColor, color, fogFactor);
    }

    fragColor = vec4(color, tex.a);
}
)GLSL";

        Magnum::GL::Shader vert{Magnum::GL::Version::GL330, Magnum::GL::Shader::Type::Vertex};
        Magnum::GL::Shader frag{Magnum::GL::Version::GL330, Magnum::GL::Shader::Type::Fragment};
        vert.addSource(VERT); frag.addSource(FRAG);
        CORRADE_INTERNAL_ASSERT_OUTPUT(vert.compile());
        CORRADE_INTERNAL_ASSERT_OUTPUT(frag.compile());
        attachShader(vert); attachShader(frag);
        
        // 2. ТУТ: Привязываем имена строго к правильным слотам!
        bindAttributeLocation(0, "position");
        bindAttributeLocation(2, "normal");       // Имя "normal" уходит на слот 1
        bindAttributeLocation(1, "textureCoordinates"); // Имя "textureCoord" уходит на слот 2
        
        CORRADE_INTERNAL_ASSERT_OUTPUT(link());

        _uTransformation = uniformLocation("transformationMatrix");
        _uNormalMatrix   = uniformLocation("normalMatrix");
        _uWorldNormal    = uniformLocation("worldNormalMatrix");
        _uProjection     = uniformLocation("projectionMatrix");
        _uDiffuseColor   = uniformLocation("diffuseColor");
        _uShininess      = uniformLocation("shininess");
        _uEmissive       = uniformLocation("emissive");
        _uLightPosView   = uniformLocation("lightPosView");
        _uLightColor     = uniformLocation("lightColor");
        _uAmbFloor       = uniformLocation("ambFloor");
        _uFogEnabled     = uniformLocation("fogEnabled");
        _uFogColor       = uniformLocation("fogColor");
        _uFogStart       = uniformLocation("fogStart");
        _uFogEnd         = uniformLocation("fogEnd");
        _uDiffuseTexture = uniformLocation("diffuseTexture");
        setUniform(_uDiffuseTexture, 0);
    }

    WorldShader& setTransformationMatrix(const Magnum::Matrix4& m) { setUniform(_uTransformation, m); return *this; }
    WorldShader& setNormalMatrix(const Magnum::Math::Matrix3x3<Magnum::Float>& m) { setUniform(_uNormalMatrix, m); return *this; }
    WorldShader& setWorldNormalMatrix(const Magnum::Math::Matrix3x3<Magnum::Float>& m) { setUniform(_uWorldNormal, m); return *this; }
    WorldShader& setProjectionMatrix(const Magnum::Matrix4& m) { setUniform(_uProjection, m); return *this; }
    WorldShader& setDiffuseColor(const Magnum::Color4& c) { setUniform(_uDiffuseColor, c); return *this; }
    WorldShader& setShininess(float s) { setUniform(_uShininess, s); return *this; }
    WorldShader& setEmissive(float e) { setUniform(_uEmissive, e); return *this; }
    WorldShader& setLightPosition(const Magnum::Vector3& p) { setUniform(_uLightPosView, p); return *this; }
    WorldShader& setLightColor(const Magnum::Color3& c) { setUniform(_uLightColor, c); return *this; }
    WorldShader& setAmbientFloor(float floor) { setUniform(_uAmbFloor, floor); return *this; }
    WorldShader& setFog(bool enabled, const Magnum::Color3& color, float start, float end) {
        setUniform(_uFogEnabled, enabled ? 1 : 0);
        if (enabled) {
            setUniform(_uFogColor, color);
            setUniform(_uFogStart, start);
            setUniform(_uFogEnd, end);
        }
        return *this;
    }
    WorldShader& bindDiffuseTexture(Magnum::GL::Texture2D& tex) { tex.bind(0); return *this; }
    WorldShader& draw(Magnum::GL::Mesh& mesh) { Magnum::GL::AbstractShaderProgram::draw(mesh); return *this; }

private:
    Magnum::Int _uTransformation, _uNormalMatrix, _uWorldNormal, _uProjection, _uDiffuseColor, 
                _uShininess, _uEmissive, _uLightPosView, _uLightColor, _uAmbFloor, 
                _uFogEnabled, _uFogColor, _uFogStart, _uFogEnd, _uDiffuseTexture;
};

class SkyShader : public Magnum::GL::AbstractShaderProgram {
public:
    typedef Magnum::GL::Attribute<0, Magnum::Vector2> Position;
    explicit SkyShader(Magnum::NoCreateT) noexcept : Magnum::GL::AbstractShaderProgram{Magnum::NoCreate} {}
    explicit SkyShader() {
        static const char* VERT = R"GLSL(
layout(location = 0) in vec2 position;
out vec2 v_ndc;
void main() { v_ndc = position; gl_Position = vec4(position, 0.9999, 1.0); }
)GLSL";
        static const char* FRAG = R"GLSL(
in vec2 v_ndc;
uniform mat4 invProjection;
uniform mat4 invView;
uniform vec3 skyTop;
uniform vec3 skyHorizon;
uniform vec3 skyBottom;
out vec4 fragColor;
void main() {
    vec4 clipPos = vec4(v_ndc, 1.0, 1.0);
    vec4 viewPos = invProjection * clipPos;
    viewPos /= viewPos.w;
    vec3 worldDir = normalize((invView * vec4(viewPos.xyz, 0.0)).xyz);
    float t = worldDir.y;
    vec3 color = (t >= 0.0) ? mix(skyHorizon, skyTop, pow(t, 0.6)) : mix(skyBottom, skyHorizon, pow(1.0 + t, 0.4));
    fragColor = vec4(color, 1.0);
}
)GLSL";
        Magnum::GL::Shader vert{Magnum::GL::Version::GL330, Magnum::GL::Shader::Type::Vertex};
        Magnum::GL::Shader frag{Magnum::GL::Version::GL330, Magnum::GL::Shader::Type::Fragment};
        vert.addSource(VERT); frag.addSource(FRAG);
        CORRADE_INTERNAL_ASSERT_OUTPUT(vert.compile());
        CORRADE_INTERNAL_ASSERT_OUTPUT(frag.compile());
        attachShader(vert); attachShader(frag);
        bindAttributeLocation(0, "position");
        CORRADE_INTERNAL_ASSERT_OUTPUT(link());
        _uInvProjection = uniformLocation("invProjection");
        _uInvView = uniformLocation("invView");
        _uSkyTop = uniformLocation("skyTop");
        _uSkyHorizon = uniformLocation("skyHorizon");
        _uSkyBottom = uniformLocation("skyBottom");
    }
    SkyShader& setMatrices(const Magnum::Matrix4& invProj, const Magnum::Matrix4& invView) {
        setUniform(_uInvProjection, invProj); setUniform(_uInvView, invView); return *this;
    }
    SkyShader& setColors(const Magnum::Color3& top, const Magnum::Color3& horizon, const Magnum::Color3& bottom) {
        setUniform(_uSkyTop, top); setUniform(_uSkyHorizon, horizon); setUniform(_uSkyBottom, bottom); return *this;
    }
    SkyShader& draw(Magnum::GL::Mesh& mesh) { Magnum::GL::AbstractShaderProgram::draw(mesh); return *this; }
private:
    Magnum::Int _uInvProjection, _uInvView, _uSkyTop, _uSkyHorizon, _uSkyBottom;
};

inline Magnum::GL::Mesh makeSkyMesh() { return Magnum::MeshTools::compile(Magnum::Primitives::squareSolid()); }

void DrawPart(
    Instance&              part,
    MeshMap&               Meshes,
    TextureMap&            Textures,
    WorldShader&           shader,
    const Magnum::Matrix4& view,
    const Magnum::Matrix4& projection,
    std::vector<Magnum::GL::Mesh>* primitivesCache,
    std::vector<Magnum::GL::Texture2D>* defaultTexCache)
{
    CFrame cf       = std::get<CFrame>(part.getCorrectlyProperty("CFrame"));
    Vec3   size     = std::get<Vec3>  (part.getCorrectlyProperty("Size"));
    Color4 color    = std::get<Color4>(part.getCorrectlyProperty("Color"));
    int    primType = std::get<int>   (part.getCorrectlyProperty("Shape"));
    float  emissive = std::get<float> (part.getCorrectlyProperty("Emissive"));

    Magnum::Matrix4 modelMatrix =
        Magnum::Matrix4::translation({cf.position.x, cf.position.y, cf.position.z})
        * Magnum::Matrix4::rotationZ(Magnum::Deg(cf.rotation.roll))
        * Magnum::Matrix4::rotationY(Magnum::Deg(cf.rotation.yaw))
        * Magnum::Matrix4::rotationX(Magnum::Deg(cf.rotation.pitch))
        * Magnum::Matrix4::scaling({size.x * 0.5f, size.y * 0.5f, size.z * 0.5f});

    Magnum::Matrix4 viewModel = view * modelMatrix;
    float b = std::max(emissive, brightness);
    Magnum::Color4 baseColor{color.r/255.f*b, color.g/255.f*b, color.b/255.f*b, color.a/255.f};

    shader.setTransformationMatrix(viewModel)
          .setNormalMatrix(viewModel.normalMatrix())
          .setWorldNormalMatrix(modelMatrix.normalMatrix())
          .setShininess(80.0f * std::max(0.0f, 1.0f - emissive))
          .setEmissive(emissive);

    if (part.isA("MeshPart")) {
        const std::string& assetName = std::get<std::string>(part.getCorrectlyProperty("Asset"));
        if(Meshes.count(assetName)) {
            auto& meshes = Meshes.at(assetName);
            std::vector<Magnum::GL::Texture2D>* textures = nullptr;

            bool hasTextures = false;
            if (Textures.count(assetName)) {
                hasTextures = true;
                textures = &Textures.at(assetName);
            }

            for (size_t i = 0; i < meshes.size(); ++i) {
                if (hasTextures && i < textures->size()) {
                    shader.bindDiffuseTexture((*textures)[i]).setDiffuseColor({b,b,b,1.f}).draw(meshes[i]);
                } else if (defaultTexCache) {
                    shader.bindDiffuseTexture((*defaultTexCache)[0]).setDiffuseColor(baseColor).draw(meshes[i]);
                }
            }
        }
    } else if (primitivesCache && defaultTexCache) {
        int idx = (primType >= (int)primitivesCache->size()) ? 0 : primType;
        shader.bindDiffuseTexture((*defaultTexCache)[0]).setDiffuseColor(baseColor).draw((*primitivesCache)[idx]);
    }
}

void drawSky(
    Instance&              Lightning,
    WorldShader&           shader,
    SkyShader&             skyShader,
    Magnum::GL::Mesh&      skyMesh,
    const Magnum::Matrix4& view,
    const Magnum::Matrix4& projection)
{
    Color4 skyColorRaw = std::get<Color4>(Lightning["SkyColor"]);
    Color4 fogColorRaw = std::get<Color4>(Lightning["FogColor"]);
    brightness     = std::get<float>(Lightning["Brightness"]);
    ambientGlobalK = std::get<float>(Lightning["OutdoorAmbient"]);

    Magnum::Color3 skyRGB{skyColorRaw.r/255.f, skyColorRaw.g/255.f, skyColorRaw.b/255.f};
    Magnum::Color3 fogRGB{fogColorRaw.r/255.f, fogColorRaw.g/255.f, fogColorRaw.b/255.f};

    Magnum::GL::defaultFramebuffer.clear(Magnum::GL::FramebufferClear::Color | Magnum::GL::FramebufferClear::Depth);
    Magnum::GL::Renderer::setDepthMask(false);
    Magnum::GL::Renderer::disable(Magnum::GL::Renderer::Feature::DepthTest);
    skyShader.setMatrices(projection.inverted(), view.inverted())
             .setColors(skyRGB*brightness, (skyRGB*0.65f+fogRGB*0.35f)*brightness, fogRGB*(brightness*0.45f))
             .draw(skyMesh);
    Magnum::GL::Renderer::enable(Magnum::GL::Renderer::Feature::DepthTest);
    Magnum::GL::Renderer::setDepthMask(true);

    gLight.lightPosView = view.transformPoint({1000.0f, 2000.0f, 1000.0f});
    gLight.lightColor   = Magnum::Color3{1.0f};
    gLight.ambFloor     = ambientGlobalK;
    gLight.fogEnabled   = std::get<bool>(Lightning["FogEnabled"]) ? 1 : 0;
    gLight.fogColor     = fogRGB;
    gLight.fogStart     = std::get<float>(Lightning["FogStart"]);
    gLight.fogEnd       = std::get<float>(Lightning["FogEnd"]);
}

void drawScene(
    Instance&              World,
    MeshMap&               Meshes,
    TextureMap&            Textures,
    WorldShader&           shader,
    const Magnum::Matrix4& view,
    const Magnum::Matrix4& projection,
    std::vector<Magnum::GL::Mesh>* pCache,
    std::vector<Magnum::GL::Texture2D>* tCache)
{
    for (Instance* const child : World.children) {
        if (child->isA("BasePart")) DrawPart(*child, Meshes, Textures, shader, view, projection, pCache, tCache);
        drawScene(*child, Meshes, Textures, shader, view, projection, pCache, tCache);
    }
}

void drawRoot(
    Instance&              Root,
    MeshMap&               Meshes,
    TextureMap&            Textures,
    WorldShader&           shader,
    SkyShader&             skyShader,
    Magnum::GL::Mesh&      skyMesh,
    const Magnum::Matrix4& view,
    const Magnum::Matrix4& projection)
{
    for (Instance* const child : Root.children) {
        if (child->isA("Lightning")) { drawSky(*child, shader, skyShader, skyMesh, view, projection); break; }
    }

    // Оптимизация: ставим общие параметры один раз на весь кадр
    shader.setProjectionMatrix(projection)
          .setLightPosition(gLight.lightPosView)
          .setLightColor(gLight.lightColor)
          .setAmbientFloor(gLight.ambFloor)
          .setFog(gLight.fogEnabled != 0, gLight.fogColor, gLight.fogStart, gLight.fogEnd);

    std::vector<Magnum::GL::Mesh>* pCache = Meshes.count("Primitives") ? &Meshes.at("Primitives") : nullptr;
    std::vector<Magnum::GL::Texture2D>* tCache = Textures.count("d") ? &Textures.at("d") : nullptr;

    for (Instance* const child : Root.children) {
        if (child->isA("World")) { drawScene(*child, Meshes, Textures, shader, view, projection, pCache, tCache); break; }
    }
}