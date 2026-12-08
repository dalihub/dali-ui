//@name pbr-shader.vert

//@version 100

precision highp float;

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

UNIFORM_BLOCK VertBlock
{
  UNIFORM highp mat4 uModelMatrix;
  UNIFORM highp mat4 uViewMatrix;
  UNIFORM highp mat4 uProjection;
};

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
  highp vec4 positionW = uModelMatrix * vec4(aPosition, 1.0);
  vWorldPosition       = positionW.xyz / positionW.w;

  highp vec4 positionV = uViewMatrix * positionW;
  // Equivalent to transpose(mat3(uViewMatrix)) * -(positionV.xyz / positionV.w),
  // written without transpose() for GLES 2.0 / 3.0 / Vulkan compatibility.
  vPositionToCamera = (-positionV.xyz / positionV.w) * mat3(uViewMatrix);

#ifdef HAS_TEXCOORD
  vTexCoord = aTexCoord;
#endif

#if defined(HAS_TANGENT) && defined(HAS_NORMAL)
  highp vec3 normal    = normalize(aNormal);
  highp vec3 tangent   = normalize(aTangent.xyz);
  highp vec3 bitangent = cross(normal, tangent) * aTangent.w;
  vTBN                 = mat3(uModelMatrix) * mat3(tangent, bitangent, normal);
#elif defined(HAS_NORMAL)
  vWorldNormal = mat3(uModelMatrix) * normalize(aNormal);
#endif

  gl_Position = uProjection * positionV;
}
