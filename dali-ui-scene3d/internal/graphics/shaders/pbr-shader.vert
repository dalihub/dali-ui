//@name pbr-shader.vert

//@version 100

precision highp float;

#ifdef MORPH_POSITION
#define MORPH 1
#endif
#ifdef MORPH_NORMAL
#define MORPH 1
#endif
#ifdef MORPH_TANGENT
#define MORPH 1
#endif
#ifdef MORPH_VERSION_2_0
#define MORPH 1
#endif

#define ADD_EXTRA_SKINNING_ATTRIBUTES
#define ADD_EXTRA_WEIGHTS

INPUT highp vec3 aPosition;
#ifdef HAS_NORMAL
INPUT highp vec3 aNormal;
#endif
#ifdef HAS_TANGENT
INPUT highp vec4 aTangent;
#endif
#ifdef HAS_TEXCOORD
INPUT highp vec2 aTexCoord;
#endif

#ifdef SKINNING
INPUT highp vec4 aJoints0;
INPUT highp vec4 aWeights0;
ADD_EXTRA_SKINNING_ATTRIBUTES
#endif

#ifdef MORPH
UNIFORM highp sampler2D sBlendShapeGeometry;
#endif

UNIFORM_BLOCK VertBlock
{
  UNIFORM highp mat4 uModelMatrix;
  UNIFORM highp mat4 uViewMatrix;
  UNIFORM highp mat4 uProjection;

#ifdef MORPH
#define MAX_BLEND_SHAPE_NUMBER 256
  UNIFORM highp int   uNumberOfBlendShapes;
  UNIFORM highp float uBlendShapeWeight[MAX_BLEND_SHAPE_NUMBER];
#ifdef MORPH_VERSION_2_0
  UNIFORM highp float uBlendShapeUnnormalizeFactor;
#else
  UNIFORM highp float uBlendShapeUnnormalizeFactor[MAX_BLEND_SHAPE_NUMBER];
#endif
  UNIFORM highp int   uBlendShapeComponentSize;
#endif
};

#ifdef SKINNING
#define MAX_BONES 256
UNIFORM_BLOCK Bones
{
  UNIFORM highp mat4 uBone[MAX_BONES];
};
#endif

OUTPUT highp vec3 vWorldPosition;
OUTPUT highp vec3 vPositionToCamera;
#ifdef HAS_TEXCOORD
OUTPUT highp vec2 vTexCoord;
#endif
#ifdef HAS_TANGENT
OUTPUT highp mat3 vTBN;
#elif defined(HAS_NORMAL)
OUTPUT highp vec3 vWorldNormal;
#endif

void main()
{
  highp vec4 localPosition = vec4(aPosition, 1.0);
#ifdef HAS_NORMAL
  highp vec3 localNormal = aNormal;
#endif
#ifdef HAS_TANGENT
  highp vec3 localTangent = aTangent.xyz;
#endif

#ifdef MORPH
  highp int width                  = textureSize(sBlendShapeGeometry, 0).x;
  highp int blendShapeBufferOffset = 0;

  for(highp int index = 0; index < uNumberOfBlendShapes; ++index)
  {
    highp int   vertexId = 0;
    highp int   x        = 0;
    highp int   y        = 0;
    highp float weight   = clamp(uBlendShapeWeight[index], 0.0, 1.0);

#ifdef MORPH_POSITION
    vertexId = VERTEX_INDEX + blendShapeBufferOffset;
    x        = vertexId % width;
    y        = vertexId / width;
    if(0.0 != weight)
    {
#ifdef MORPH_VERSION_2_0
      highp float unnormalizeFactor = uBlendShapeUnnormalizeFactor;
#else
      highp float unnormalizeFactor = uBlendShapeUnnormalizeFactor[index];
#endif
      localPosition.xyz += weight * unnormalizeFactor * (texelFetch(sBlendShapeGeometry, ivec2(x, y), 0).xyz - 0.5);
    }
    blendShapeBufferOffset += uBlendShapeComponentSize;
#endif

#if defined(MORPH_NORMAL) && defined(HAS_NORMAL)
    vertexId = VERTEX_INDEX + blendShapeBufferOffset;
    x        = vertexId % width;
    y        = vertexId / width;
    if(0.0 != weight)
    {
      localNormal += weight * 2.0 * (texelFetch(sBlendShapeGeometry, ivec2(x, y), 0).xyz - 0.5);
    }
    blendShapeBufferOffset += uBlendShapeComponentSize;
#endif

#if defined(MORPH_TANGENT) && defined(HAS_TANGENT)
    vertexId = VERTEX_INDEX + blendShapeBufferOffset;
    x        = vertexId % width;
    y        = vertexId / width;
    if(0.0 != weight)
    {
      localTangent += weight * 2.0 * (texelFetch(sBlendShapeGeometry, ivec2(x, y), 0).xyz - 0.5);
    }
    blendShapeBufferOffset += uBlendShapeComponentSize;
#endif
  }
#endif

#ifdef SKINNING
  highp mat4 bone =
    uBone[int(aJoints0.x)] * aWeights0.x +
    uBone[int(aJoints0.y)] * aWeights0.y +
    uBone[int(aJoints0.z)] * aWeights0.z +
    uBone[int(aJoints0.w)] * aWeights0.w;

  ADD_EXTRA_WEIGHTS

  highp vec4 positionW = bone * localPosition;
#ifdef HAS_NORMAL
  highp mat3 normalTransform = mat3(bone);
#endif
#else
  highp vec4 positionW = uModelMatrix * localPosition;
#ifdef HAS_NORMAL
  highp mat3 normalTransform = mat3(uModelMatrix);
#endif
#endif

  vWorldPosition = positionW.xyz / positionW.w;

  highp vec4 positionV = uViewMatrix * positionW;
  // Equivalent to transpose(mat3(uViewMatrix)) * -(positionV.xyz / positionV.w),
  // written without transpose() for GLES 2.0 / 3.0 / Vulkan compatibility.
  vPositionToCamera = (-positionV.xyz / positionV.w) * mat3(uViewMatrix);

#ifdef HAS_TEXCOORD
  vTexCoord = aTexCoord;
#endif

#if defined(HAS_TANGENT) && defined(HAS_NORMAL)
  highp vec3 normal    = normalize(localNormal);
  highp vec3 tangent   = normalize(localTangent);
  highp vec3 bitangent = cross(normal, tangent) * aTangent.w;
  vTBN                 = normalTransform * mat3(tangent, bitangent, normal);
#elif defined(HAS_NORMAL)
  vWorldNormal = normalTransform * normalize(localNormal);
#endif

  gl_Position = uProjection * positionV;
}
