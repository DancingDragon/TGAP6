#include "Common.hlsli"
#include "Materials/MaterialParameters.hlsli"
#include "Materials/Material.hlsli"


VStoPS main(Vertex aVertex)
{
    MaterialVertexParameters parameters = (MaterialVertexParameters)0;
    
    parameters.worldPosition = aVertex.position;
    parameters.vertexColor = aVertex.color;
    parameters.worldNormal = aVertex.normal;
    parameters.worldTangent = aVertex.tangent;
    parameters.uv0 = aVertex.uv0;
    parameters.uv1 = aVertex.uv1;

    MaterialVertex(parameters);
    
    VStoPS result = (VStoPS) 0;
    result.position = parameters.worldPosition;
    result.color = parameters.vertexColor;
    result.normal = parameters.worldNormal;
    result.tangent = parameters.worldTangent;
    result.uv0 = parameters.uv0;
    result.uv1 = parameters.uv1;

    return result;
}