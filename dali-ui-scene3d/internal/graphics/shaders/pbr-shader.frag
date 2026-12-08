//@name pbr-shader.frag

//@version 100

precision highp float;

// Samplers MUST stay in exact slot order matching Material3D::PopulateTextureSet() and ModelPrimitive3D:
// 1..5 optional material textures, followed by 6..8 IBL textures.
#ifdef HAS_BASE_COLOR_TEXTURE
UNIFORM sampler2D sBaseColor;
#endif
#ifdef HAS_METALLIC_ROUGHNESS_TEXTURE
UNIFORM sampler2D sMetallicRoughness;
#endif
#ifdef HAS_NORMAL_TEXTURE
UNIFORM sampler2D sNormal;
#endif
#ifdef HAS_OCCLUSION_TEXTURE
UNIFORM sampler2D sOcclusion;
#endif
#ifdef HAS_EMISSIVE_TEXTURE
UNIFORM sampler2D sEmissive;
#endif

UNIFORM sampler2D   sBrdfLUT;
UNIFORM samplerCube sDiffuseEnvSampler;
UNIFORM samplerCube sSpecularEnvSampler;

UNIFORM_BLOCK FragBlock
{
  UNIFORM lowp vec4     uColor;
  UNIFORM lowp vec4     uBaseColorFactor;
  UNIFORM lowp float    uMetallicFactor;
  UNIFORM lowp float    uRoughnessFactor;
  UNIFORM mediump vec3  uEmissiveFactor;
  UNIFORM mediump float uIblIntensity;
  UNIFORM mediump float uMaxLOD;
  UNIFORM mediump vec3  uYDirection;

#ifdef ALPHA_MODE_MASK
  UNIFORM highp float uAlphaCutoff;
#endif
#ifdef HAS_NORMAL_TEXTURE
  UNIFORM mediump float uNormalScale;
#endif
#ifdef HAS_OCCLUSION_TEXTURE
  UNIFORM mediump float uOcclusionStrength;
#endif
#ifdef HAS_BASE_COLOR_TRANSFORM
  UNIFORM highp mat3 uBaseColorTextureTransform;
#endif
#ifdef HAS_METALLIC_ROUGHNESS_TRANSFORM
  UNIFORM highp mat3 uMetallicRoughnessTextureTransform;
#endif
#ifdef HAS_NORMAL_TRANSFORM
  UNIFORM highp mat3 uNormalTextureTransform;
#endif
#ifdef HAS_OCCLUSION_TRANSFORM
  UNIFORM highp mat3 uOcclusionTextureTransform;
#endif
#ifdef HAS_EMISSIVE_TRANSFORM
  UNIFORM highp mat3 uEmissiveTextureTransform;
#endif
};

INPUT highp vec3 vWorldPosition;
INPUT highp vec3 vPositionToCamera;
#ifdef HAS_TEXCOORD
INPUT highp vec2 vTexCoord;
#endif
#ifdef HAS_TANGENT
INPUT highp mat3 vTBN;
#elif defined(HAS_NORMAL)
INPUT highp vec3 vWorldNormal;
#endif

const highp float c_MinRoughness = 0.04;

highp vec3 srgbToLinear(highp vec3 color)
{
  return pow(max(color, vec3(0.0)), vec3(2.2));
}

highp vec3 linearToSrgb(highp vec3 color)
{
  return pow(max(color, vec3(0.0)), vec3(1.0 / 2.2));
}

highp vec2 computeTextureTransform(highp vec2 texCoord, highp mat3 textureTransform)
{
  return vec2(textureTransform * vec3(texCoord, 1.0));
}

#if defined(HAS_NORMAL_TEXTURE) && !defined(HAS_TANGENT)
highp mat3 computeCotangentFrame(highp vec3 N, highp vec3 p, highp vec2 uv)
{
  highp vec3 dp1  = dFdx(p);
  highp vec3 dp2  = dFdy(p);
  highp vec2 duv1 = dFdx(uv);
  highp vec2 duv2 = dFdy(uv);

  highp vec3  dp2perp = cross(dp2, N);
  highp vec3  dp1perp = cross(N, dp1);
  highp vec3  T       = dp2perp * duv1.x + dp1perp * duv2.x;
  highp vec3  B       = dp2perp * duv1.y + dp1perp * duv2.y;
  highp float invmax  = inversesqrt(max(dot(T, T), dot(B, B)) + 1e-8);
  return mat3(T * invmax, B * invmax, N);
}
#endif

void main()
{
  // Base color (glTF 2.0: baseColorTexture is sRGB, baseColorFactor is linear)
#ifdef HAS_BASE_COLOR_TEXTURE
#ifdef HAS_BASE_COLOR_TRANSFORM
  highp vec2 baseColorUV = computeTextureTransform(vTexCoord, uBaseColorTextureTransform);
#else
  highp vec2 baseColorUV = vTexCoord;
#endif
  highp vec4 baseColorSample = TEXTURE(sBaseColor, baseColorUV);
  highp vec4 baseColor       = vec4(srgbToLinear(baseColorSample.rgb), baseColorSample.a) * uBaseColorFactor;
#else
  highp vec4 baseColor = uBaseColorFactor;
#endif

  // Alpha mode handling
#ifdef ALPHA_MODE_MASK
  if(baseColor.a < uAlphaCutoff)
  {
    discard;
  }
  baseColor.a = 1.0;
#elif defined(ALPHA_MODE_OPAQUE)
  baseColor.a = 1.0;
#endif

  // Metallic (B channel) and Roughness (G channel)
  highp float metallic            = uMetallicFactor;
  highp float perceptualRoughness = uRoughnessFactor;
#ifdef HAS_METALLIC_ROUGHNESS_TEXTURE
#ifdef HAS_METALLIC_ROUGHNESS_TRANSFORM
  highp vec2 mrUV = computeTextureTransform(vTexCoord, uMetallicRoughnessTextureTransform);
#else
  highp vec2 mrUV = vTexCoord;
#endif
  highp vec4 mrSample = TEXTURE(sMetallicRoughness, mrUV);
  metallic *= mrSample.b;
  perceptualRoughness *= mrSample.g;
#endif
  metallic            = clamp(metallic, 0.0, 1.0);
  perceptualRoughness = clamp(perceptualRoughness, c_MinRoughness, 1.0);

  // Surface normal
#ifdef HAS_TANGENT
  highp vec3 n = normalize(vTBN[2]);
#elif defined(HAS_NORMAL)
  highp vec3 n = normalize(vWorldNormal);
#else
  highp vec3  flatCross = cross(dFdx(vWorldPosition), dFdy(vWorldPosition));
  highp float flatLen   = length(flatCross);
  highp vec3  n         = (flatLen > 1e-6) ? (flatCross / flatLen) : vec3(0.0, 0.0, 1.0);
#endif

#ifdef HAS_NORMAL_TEXTURE
#ifdef HAS_NORMAL_TRANSFORM
  highp vec2 normalUV = computeTextureTransform(vTexCoord, uNormalTextureTransform);
#else
  highp vec2 normalUV = vTexCoord;
#endif
  highp vec3 tangentNormal = (2.0 * TEXTURE(sNormal, normalUV).rgb - 1.0) * vec3(uNormalScale, uNormalScale, 1.0);
#ifdef HAS_TANGENT
  n = normalize(vTBN * tangentNormal);
#else
  highp mat3 cotangentTBN = computeCotangentFrame(n, vWorldPosition, normalUV);
  n                       = normalize(cotangentTBN * tangentNormal);
#endif
#endif

  if(!gl_FrontFacing)
  {
    n = -n;
  }

  // Split-Sum IBL with multiple scattering
  highp vec3  f0         = mix(vec3(0.04), baseColor.rgb, metallic);
  highp vec3  v          = normalize(vPositionToCamera);
  highp float NdotV      = clamp(abs(dot(n, v)), 0.001, 1.0);
  highp vec3  reflection = -normalize(reflect(v, n));

  highp vec3 brdf   = TEXTURE(sBrdfLUT, vec2(NdotV, 1.0 - perceptualRoughness)).rgb;
  highp vec3 Fr     = max(vec3(1.0 - perceptualRoughness), f0) - f0;
  highp vec3 k_S    = f0 + Fr * pow(1.0 - NdotV, 5.0);
  highp vec3 FssEss = k_S * brdf.x + brdf.y;

  // Specular IBL
  highp float lod           = perceptualRoughness * max(uMaxLOD - 1.0, 0.0);
  highp vec3  specularLight = srgbToLinear(textureLod(sSpecularEnvSampler, reflection * uYDirection, lod).rgb);
  highp vec3  specular      = specularLight * FssEss;

  // Diffuse IBL + Multiple Scattering
  highp vec3  diffuseColor = mix(baseColor.rgb, vec3(0.0), metallic);
  highp vec3  irradiance   = srgbToLinear(TEXTURE(sDiffuseEnvSampler, n * uYDirection).rgb);
  highp float Ems          = 1.0 - (brdf.x + brdf.y);
  highp vec3  F_avg        = f0 + (1.0 - f0) / 21.0;
  highp vec3  FmsEms       = Ems * FssEss * F_avg / (1.0 - F_avg * Ems);
  highp vec3  k_D          = diffuseColor * (1.0 - FssEss + FmsEms);
  highp vec3  diffuse      = (FmsEms + k_D) * irradiance;

  highp vec3 color = (diffuse + specular) * uIblIntensity;

  // Ambient Occlusion (R channel)
#ifdef HAS_OCCLUSION_TEXTURE
#ifdef HAS_OCCLUSION_TRANSFORM
  highp vec2 occlusionUV = computeTextureTransform(vTexCoord, uOcclusionTextureTransform);
#else
  highp vec2 occlusionUV = vTexCoord;
#endif
  highp float ao = TEXTURE(sOcclusion, occlusionUV).r;
  color          = mix(color, color * ao, uOcclusionStrength);
#endif

  // Emissive (glTF 2.0: emissiveTexture is sRGB, emissiveFactor is linear)
#ifdef HAS_EMISSIVE_TEXTURE
#ifdef HAS_EMISSIVE_TRANSFORM
  highp vec2 emissiveUV = computeTextureTransform(vTexCoord, uEmissiveTextureTransform);
#else
  highp vec2 emissiveUV = vTexCoord;
#endif
  highp vec3 emissive = srgbToLinear(TEXTURE(sEmissive, emissiveUV).rgb) * uEmissiveFactor;
#else
  highp vec3 emissive = uEmissiveFactor;
#endif
  color += emissive;

  gl_FragColor = vec4(linearToSrgb(color), baseColor.a) * uColor;
}
