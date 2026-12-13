float phi=(uv.x-.5)*6.28318530718;
float lat=(.5-uv.y)*3.14159265359;
float3 n=float3(-cos(phi)*cos(lat),sin(phi)*cos(lat),sin(lat));
float3 east=float3(sin(phi),cos(phi),0);
float3 north=float3(cos(phi)*sin(lat),-sin(phi)*sin(lat),cos(lat));
float3 sun=normalize(Sol);
float nl=dot(n,sun);
float3 h=Texture2DSample(Terrain,TerrainSampler,uv).rgb;
float mask=smoothstep(.15,.83,Texture2DSample(Land,LandSampler,uv).r);
float3 photo=Texture2DSample(Atlas,AtlasSampler,uv).rgb;
float rock=saturate(dot(photo,float3(.26,.65,.09))*2.8);
float3 soil=lerp(float3(.105,.051,.030),float3(.46,.228,.094),saturate(.21+rock*.39+mask*.27+(h.r-.5)*.8));
soil*=.58+h.g*.73;
float3 stone=lerp(soil,float3(.52,.38,.26),smoothstep(.72,.96,h.r)*.65);
stone=lerp(stone,float3(.64,.48,.35),smoothstep(.81,1.,abs(n.z)+h.g*.055)*.44);
float2 texel=float2(.00048828125,.0009765625);
float micro=nl;
if(Quality>.5){
 float hx=Texture2DSampleLevel(Terrain,TerrainSampler,uv+float2(texel.x,0),1).g;
 float hy=Texture2DSampleLevel(Terrain,TerrainSampler,uv+float2(0,texel.y),1).g;
 micro=dot(normalize(n+east*(h.g-hx)*.44+north*(hy-h.g)*.44),sun);
}
float2 drift=float2(Clock*.000011,0);
float dust=Texture2DSample(Dust,DustSampler,uv+drift).r;
float shade=0;
if(Rays>.5 && nl>-.1){
 float t=-nl+sqrt(nl*nl+.012036);
 float3 hit=normalize(n+sun*t);
 float2 p=float2(atan2(hit.y,-hit.x)*.159154943+.5,.5-asin(clamp(hit.z,-1.,1.))*.318309886)+drift;
 shade=Texture2DSampleLevel(Dust,DustSampler,p,1.5).r;
 if(Quality>2.5)shade=(shade*2+Texture2DSampleLevel(Dust,DustSampler,p+texel,1.5).r+Texture2DSampleLevel(Dust,DustSampler,p-texel,1.5).r)*.25;
}
float day=smoothstep(-.105,.18,nl);
float3 ground=stone*(.009+day*(.11+max(0.,micro)*1.47)*(1.-shade*.4));
ground=lerp(ground,float3(.67,.415,.245)*(.018+max(nl,0.)*.86),dust*.21);
float rim=pow(saturate(1.-abs(dot(normalize(NormalW),normalize(Eye)))),3.6);
float3 air=lerp(float3(.09,.18,.27),float3(1.,.43,.125),smoothstep(-.22,.39,nl));
float dusk=pow(saturate(1.-abs(nl)*4.4),3.);
return ground+rim*air*(.06+day*.8)+float3(.048,.011,.002)*dusk*(.25+rim);
