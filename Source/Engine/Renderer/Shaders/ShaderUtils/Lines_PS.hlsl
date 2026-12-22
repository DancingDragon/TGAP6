//#include "Common.hlsli"


//Texture2D Depth : register(t25);
//SamplerState Sampler : register(s2);
//read depth buffer and fade if behind stuff
//or smth...

struct Input
{
    float4 position : SV_Position;
    float4 color : COLOR;
};

float4 main(Input input) : SV_TARGET
{

    return input.color;
}