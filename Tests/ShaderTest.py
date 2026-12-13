from pathlib import Path
import subprocess
import sys
import tempfile

root=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as tmp:
    for name,maps in [("Planet",["Terrain","Land","Atlas","Dust"]),("Sky",["SkyMap"])]:
        path=Path(tmp)/(name+".frag.hlsl")
        target=path.with_suffix(".spv")
        src="""#define Texture2DSample(t,s,u) t.Sample(s,u)
#define Texture2DSampleLevel(t,s,u,l) t.SampleLevel(s,u,l)
"""
        for i,k in enumerate(maps):
            src+=f"Texture2D {k}:register(t{i}); SamplerState {k}Sampler:register(s{i});\n"
        src+="cbuffer Parameters:register(b0){float3 Sol;float Quality;float Rays;float Clock;};\n"
        src+="float3 main(float2 uv:TEXCOORD0,float3 NormalW:TEXCOORD1,float3 Eye:TEXCOORD2):SV_Target0{\n"
        src+=(root/"Tools"/(name+".hlsl")).read_text()+"\n}"
        path.write_text(src)
        subprocess.run([sys.argv[1],"-D","-V","--auto-map-bindings","-S","frag","-e","main","-o",str(target),str(path)],check=True)
        subprocess.run([sys.argv[2],str(target)],check=True)
