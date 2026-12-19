/* PALACE: cinematic preset department for TRANCE.
   120 families: 20 core departments x 500 + 100 expansion families x 1000 = 110,000 presets.
   Presets are deterministic recipes (family id + index -> parameter set), exactly like the existing banks.
   Nothing is stored per preset; metadata is computed lazily and cached per family.
   Pure generator part runs in Node (tools/palace_validate.js); UI part only runs in a browser. */
(()=>{
'use strict';
const G=typeof globalThis!=='undefined'?globalThis:window;
const rng=a=>()=>{a|=0;a=a+0x6D2B79F5|0;let t=Math.imul(a^a>>>15,1|a);t=t+Math.imul(t^t>>>7,61|t)^t;return((t^t>>>14)>>>0)/4294967296};
const lerp=(r,u)=>r[0]+(r[1]-r[0])*u,cl=(v,a=0,b=1)=>Math.max(a,Math.min(b,v));
const halton=(i,b)=>{let f=1,x=0;i=i+1;while(i>0){f/=b;x+=f*(i%b);i=Math.floor(i/b)}return x};
/* ---------- sonic character vocabulary (bit positions are the mask bits) ---------- */
const V={
 freq:['Warm','Dark','Bright','Airy','Deep','Subby','Glassy','Crisp','Silky','Thick','Hollow','Smooth','Sparkling'],
 tex:['Lush','Rich','Creamy','Velvety','Crystalline','Dusty','Granular','Analog','Organic','Metallic','Soft'],
 mov:['Evolving','Breathing','Swelling','Floating','Pulsing','Morphing','Drifting','Sweeping','Sustained'],
 spa:['Wide','Expansive','Intimate','Distant','Immersive','Spacious','Dry','Reverberant'],
 emo:['Dreamy','Romantic','Nostalgic','Melancholic','Peaceful','Heavenly','Magical','Mysterious','Hopeful','Cinematic'],
 eng:['Analog','Wavetable','FM','Granular','Sample','Physical','Additive','Hybrid']};
const ix=(k,n)=>V[k].indexOf(n);
const TY=['sawtooth','square','triangle','sine'];
/* real engine recipes of the existing synth (ENG table in the engine): oscillator 2 and 3 waveforms */
const ENGR=[['sawtooth','square','sawtooth'],['sine','triangle','sine'],['sine','sine','triangle'],['square','sine','sawtooth'],['sine','sine','sine'],['sine','sine','triangle'],['sawtooth','sawtooth','triangle'],['triangle','sawtooth','sine'],['sawtooth','square','triangle'],['square','sawtooth','triangle']];
/* ---------- family definitions ---------- */
/* ranges are [lo,hi]; fx = [name, probability, mixLo, mixHi]; only effects that exist in the synth and need no sample */
const R=(a,b)=>[a,b];
function F(o){return Object.assign({w:[0,2,3],oct:[0],sub:R(0,.15),lfo:R(.1,1.5),ld:R(0,.2),lt:'cut',uv:[1,3],ud:R(4,16),vin:R(.2,.6),fx:[],tf:[],tt:[],tm:[],ts:[],te:[]},o)}
const CORE=[
 F({n:'Lush Ambient Pads',p:'Lush',inst:'Pad',el:'Hybrid',real:0,a:R(.35,.9),d:R(.4,.8),s:R(.7,1),r:R(.5,.95),cut:R(.25,.65),res:R(0,.2),fe:R(.05,.35),sp:R(.55,1),rv:R(.45,.85),dl:R(.05,.3),sub:R(.05,.3),ld:R(.05,.35),uv:[3,5,7],fx:[['Chorus',.7,.3,.7],['Airglow',.3,.2,.5]],tf:['Warm','Silky','Smooth'],tt:['Lush','Creamy','Soft'],tm:['Swelling','Floating','Sustained'],ts:['Wide','Spacious','Immersive'],te:['Dreamy','Peaceful','Romantic']}),
 F({n:'Dreamy Atmospheric Pads',p:'Dream',inst:'Pad',el:'Wavetable',real:8,a:R(.3,.85),d:R(.5,.9),s:R(.6,1),r:R(.55,1),cut:R(.3,.75),res:R(.02,.3),fe:R(.1,.5),sp:R(.5,1),rv:R(.5,.9),dl:R(.1,.4),ld:R(.1,.5),uv:[2,4,6],fx:[['Chorus',.5,.3,.6],['Phaser',.35,.2,.5],['Parallax Well',.3,.2,.5]],tf:['Airy','Silky','Smooth'],tt:['Velvety','Soft','Lush'],tm:['Morphing','Drifting','Floating'],ts:['Expansive','Distant','Wide'],te:['Dreamy','Nostalgic','Mysterious']}),
 F({n:'Celestial & Heavenly Pads',p:'Halo',inst:'Pad',el:'Additive',real:4,w:[3,2],a:R(.45,.95),d:R(.5,.9),s:R(.7,1),r:R(.65,1),cut:R(.45,.9),res:R(0,.15),fe:R(.05,.3),sp:R(.6,1),rv:R(.6,.95),dl:R(.1,.35),oct:[0,0,1],ld:R(.05,.3),uv:[2,4],fx:[['Airglow',.8,.4,.8],['Parallax Well',.5,.3,.6],['Chorus',.4,.2,.5]],tf:['Airy','Bright','Sparkling'],tt:['Crystalline','Soft','Velvety'],tm:['Swelling','Floating','Sustained'],ts:['Expansive','Reverberant','Immersive'],te:['Heavenly','Peaceful','Hopeful']}),
 F({n:'Cinematic Synth Textures',p:'Cine',inst:'Texture',el:'Hybrid',real:9,w:[0,1,2],a:R(.3,.9),d:R(.5,.9),s:R(.5,1),r:R(.5,1),cut:R(.15,.6),res:R(.1,.5),fe:R(.2,.7),sp:R(.5,1),rv:R(.45,.9),dl:R(.1,.45),ld:R(.2,.6),uv:[3,5],fx:[['Comb',.35,.2,.5],['Phaser',.4,.2,.5],['Parallax Well',.4,.2,.6],['MBComp',.3,.3,.6]],tf:['Dark','Deep','Hollow'],tt:['Rich','Analog','Dusty'],tm:['Evolving','Sweeping','Morphing'],ts:['Immersive','Expansive','Distant'],te:['Cinematic','Mysterious','Melancholic']}),
 F({n:'Warm Analog Pads',p:'Amber',inst:'Pad',el:'Analog',real:0,w:[0,0,2],a:R(.2,.65),d:R(.4,.7),s:R(.65,.95),r:R(.35,.8),cut:R(.25,.6),res:R(.05,.3),fe:R(.1,.4),sp:R(.4,.85),rv:R(.25,.65),dl:R(.05,.25),sub:R(.1,.35),ld:R(.05,.25),uv:[2,3,5],vin:R(.5,1),fx:[['Chorus',.75,.3,.7],['Tremolo',.1,.1,.3],['TapeEcho',.3,.2,.5]],tf:['Warm','Thick','Smooth'],tt:['Analog','Rich','Creamy'],tm:['Breathing','Drifting','Sustained'],ts:['Wide','Intimate','Spacious'],te:['Nostalgic','Romantic','Peaceful']}),
 F({n:'Emotional Piano',p:'Felt',inst:'Piano',el:'Sample',real:1,w:[3,2],a:R(0,.02),d:R(.35,.8),s:R(.05,.45),r:R(.25,.7),cut:R(.35,.75),res:R(0,.1),fe:R(.3,.7),sp:R(.1,.5),rv:R(.3,.7),dl:R(0,.2),oct:[-1,0,0],ld:R(0,.08),uv:[1,2],ud:R(2,8),vin:R(.3,.9),fx:[['EQ',.3,.3,.6],['TapeEcho',.2,.15,.4]],tf:['Warm','Silky','Hollow'],tt:['Soft','Organic','Dusty'],tm:['Sustained','Breathing'],ts:['Intimate','Spacious','Distant'],te:['Melancholic','Romantic','Nostalgic']}),
 F({n:'Ethereal Strings',p:'Silk',inst:'Strings',el:'Analog',real:6,w:[0,2],a:R(.25,.7),d:R(.4,.7),s:R(.75,1),r:R(.4,.85),cut:R(.35,.75),res:R(0,.15),fe:R(.1,.4),sp:R(.6,1),rv:R(.4,.8),dl:R(.05,.2),ld:R(.1,.35),lt:'pitch',uv:[3,5,7],fx:[['Chorus',.85,.4,.8],['Airglow',.2,.2,.4]],tf:['Silky','Airy','Smooth'],tt:['Velvety','Soft','Organic'],tm:['Swelling','Breathing','Sustained'],ts:['Wide','Spacious','Expansive'],te:['Romantic','Heavenly','Hopeful']}),
 F({n:'Orchestral Atmospheres',p:'Opus',inst:'Orchestral',el:'Hybrid',real:6,w:[0,2],a:R(.3,.8),d:R(.5,.8),s:R(.6,1),r:R(.5,.9),cut:R(.3,.7),res:R(0,.2),fe:R(.15,.5),sp:R(.6,1),rv:R(.5,.9),dl:R(.05,.25),oct:[-1,0,0],sub:R(.05,.3),ld:R(.1,.35),uv:[4,6,7],fx:[['Chorus',.7,.3,.7],['MBComp',.4,.3,.6],['EQ',.3,.3,.6]],tf:['Thick','Warm','Deep'],tt:['Rich','Organic','Lush'],tm:['Swelling','Evolving','Sustained'],ts:['Expansive','Immersive','Reverberant'],te:['Cinematic','Hopeful','Melancholic']}),
 F({n:'Deep Cinematic Bass Pads',p:'Abyss',inst:'Bass Pad',el:'Analog',real:0,w:[0,2,3],a:R(.2,.7),d:R(.5,.9),s:R(.7,1),r:R(.45,.9),cut:R(.08,.4),res:R(0,.3),fe:R(.1,.45),sp:R(.2,.7),rv:R(.3,.7),dl:R(0,.2),oct:[-2,-1,-1],sub:R(.35,.8),ld:R(.05,.3),uv:[1,3,5],vin:R(.5,1),fx:[['MBComp',.5,.3,.6],['Distortion',.2,.1,.25],['EQ',.3,.3,.5]],tf:['Deep','Subby','Dark'],tt:['Rich','Analog','Velvety'],tm:['Sustained','Breathing','Swelling'],ts:['Immersive','Intimate','Distant'],te:['Cinematic','Mysterious','Melancholic']}),
 F({n:'Crystal & Glass Textures',p:'Prism',inst:'Glass',el:'FM',real:2,w:[3,2],a:R(0,.2),d:R(.6,.95),s:R(.05,.5),r:R(.5,.95),cut:R(.55,.95),res:R(0,.3),fe:R(.1,.5),sp:R(.3,.9),rv:R(.5,.95),dl:R(.15,.45),oct:[0,1,1],ld:R(.05,.3),uv:[1,3],fx:[['Airglow',.7,.4,.8],['Parallax Well',.4,.2,.6],['Comb',.2,.1,.3]],tf:['Glassy','Bright','Sparkling'],tt:['Crystalline','Metallic','Soft'],tm:['Evolving','Floating','Morphing'],ts:['Wide','Reverberant','Spacious'],te:['Magical','Mysterious','Heavenly']}),
 F({n:'Soft Bells & Chimes',p:'Chime',inst:'Bell',el:'FM',real:2,w:[3],a:R(0,.01),d:R(.55,.95),s:R(0,.15),r:R(.5,.95),cut:R(.5,.9),res:R(0,.15),fe:R(.05,.4),sp:R(.2,.7),rv:R(.45,.9),dl:R(.1,.4),oct:[0,1,1],ld:R(0,.1),uv:[1,2],fx:[['Airglow',.5,.2,.6],['TapeEcho',.3,.2,.5]],tf:['Bright','Glassy','Crisp'],tt:['Metallic','Crystalline','Soft'],tm:['Sustained','Floating'],ts:['Spacious','Reverberant','Intimate'],te:['Magical','Peaceful','Hopeful']}),
 F({n:'Dreamy Synth Leads',p:'Haze',inst:'Lead',el:'Wavetable',real:8,w:[0,1,2],a:R(0,.15),d:R(.3,.7),s:R(.6,1),r:R(.3,.7),cut:R(.4,.85),res:R(.05,.4),fe:R(.2,.6),sp:R(.3,.8),rv:R(.35,.8),dl:R(.2,.5),oct:[0,0,1],ld:R(.1,.4),lt:'pitch',lfo:R(3,6),uv:[2,3,4],fx:[['TapeEcho',.5,.2,.5],['Chorus',.45,.2,.5],['Phaser',.2,.2,.4]],tf:['Silky','Bright','Smooth'],tt:['Creamy','Analog','Soft'],tm:['Sustained','Drifting'],ts:['Wide','Spacious'],te:['Dreamy','Hopeful','Nostalgic']}),
 F({n:'Atmospheric Melodies',p:'Aria',inst:'Melody',el:'Hybrid',real:8,w:[2,3,0],a:R(0,.1),d:R(.4,.8),s:R(.3,.8),r:R(.4,.8),cut:R(.4,.8),res:R(0,.25),fe:R(.2,.6),sp:R(.3,.8),rv:R(.45,.85),dl:R(.2,.5),oct:[0,0,1],ld:R(.05,.25),lt:'pitch',lfo:R(3,6),uv:[1,2,3],fx:[['TapeEcho',.6,.2,.5],['Chorus',.4,.2,.5]],tf:['Silky','Warm','Bright'],tt:['Soft','Velvety','Creamy'],tm:['Floating','Sustained'],ts:['Spacious','Distant','Wide'],te:['Romantic','Hopeful','Nostalgic']}),
 F({n:'Angelic Choir & Vocal Pads',p:'Seraph',inst:'Choir',el:'Additive',real:7,w:[2,3],a:R(.3,.8),d:R(.5,.8),s:R(.7,1),r:R(.5,.9),cut:R(.4,.75),res:R(.1,.45),fe:R(.05,.3),sp:R(.5,1),rv:R(.55,.95),dl:R(.05,.25),ld:R(.1,.35),lt:'amp',lfo:R(.3,1.2),uv:[3,5,7],fx:[['Chorus',.6,.3,.6],['Wah',.15,.15,.3],['Airglow',.4,.2,.5]],tf:['Hollow','Airy','Silky'],tt:['Organic','Velvety','Soft'],tm:['Breathing','Swelling','Sustained'],ts:['Expansive','Reverberant','Immersive'],te:['Heavenly','Peaceful','Hopeful']}),
 F({n:'Harp, Flute & Organic Instruments',p:'Grove',inst:'Organic',el:'Physical',real:1,w:[3,2],a:R(0,.12),d:R(.3,.75),s:R(.05,.6),r:R(.25,.65),cut:R(.4,.85),res:R(0,.2),fe:R(.2,.6),sp:R(.1,.6),rv:R(.3,.7),dl:R(.05,.3),oct:[0,0,1],ld:R(0,.15),lt:'pitch',lfo:R(4,6),uv:[1,2],fx:[['TapeEcho',.3,.15,.4],['EQ',.2,.3,.5]],tf:['Warm','Hollow','Crisp'],tt:['Organic','Soft','Dusty'],tm:['Breathing','Sustained'],ts:['Intimate','Spacious','Dry'],te:['Peaceful','Nostalgic','Hopeful']}),
 F({n:'Magical & Fantasy Textures',p:'Fable',inst:'Texture',el:'FM',real:2,w:[3,2,0],a:R(.05,.5),d:R(.5,.95),s:R(.3,.9),r:R(.5,1),cut:R(.45,.9),res:R(.05,.4),fe:R(.2,.65),sp:R(.5,1),rv:R(.55,.95),dl:R(.15,.5),oct:[0,1],ld:R(.15,.5),uv:[2,4],fx:[['Airglow',.6,.3,.7],['Parallax Well',.5,.3,.6],['Phaser',.3,.2,.4],['Ring',.1,.05,.15]],tf:['Sparkling','Glassy','Airy'],tt:['Crystalline','Metallic','Lush'],tm:['Evolving','Morphing','Floating'],ts:['Immersive','Wide','Expansive'],te:['Magical','Mysterious','Dreamy']}),
 F({n:'Ambient Arpeggios',p:'Cascade',inst:'Arpeggio',el:'Analog',real:0,w:[2,3,1],a:R(0,.02),d:R(.2,.5),s:R(0,.2),r:R(.35,.75),cut:R(.35,.8),res:R(.05,.4),fe:R(.3,.8),sp:R(.3,.8),rv:R(.45,.85),dl:R(.3,.5),oct:[0,0,1],ld:R(0,.15),uv:[1,2,3],fx:[['TapeEcho',.8,.3,.6],['Delay',.4,.2,.5],['Chorus',.3,.2,.4]],tf:['Crisp','Bright','Glassy'],tt:['Soft','Analog','Crystalline'],tm:['Pulsing','Floating'],ts:['Wide','Spacious','Reverberant'],te:['Hopeful','Dreamy','Magical']}),
 F({n:'Evolving Soundscapes',p:'Vista',inst:'Soundscape',el:'Granular',real:4,w:[0,2,3],a:R(.5,.98),d:R(.6,.95),s:R(.6,1),r:R(.7,1),cut:R(.15,.65),res:R(.05,.35),fe:R(.2,.7),sp:R(.6,1),rv:R(.6,.95),dl:R(.2,.5),ld:R(.3,.7),lfo:R(.05,.6),uv:[3,6],fx:[['Parallax Well',.8,.4,.8],['Phaser',.4,.2,.5],['Comb',.3,.1,.4],['AutoPan',.4,.2,.5]],tf:['Airy','Deep','Hollow'],tt:['Granular','Dusty','Lush'],tm:['Evolving','Drifting','Morphing'],ts:['Immersive','Expansive','Distant'],te:['Mysterious','Dreamy','Cinematic']}),
 F({n:'Hybrid Instrument Layers',p:'Fusion',inst:'Hybrid',el:'Hybrid',real:9,w:[0,2,3],a:R(.05,.5),d:R(.4,.8),s:R(.5,.95),r:R(.4,.85),cut:R(.3,.75),res:R(0,.3),fe:R(.2,.6),sp:R(.4,.9),rv:R(.4,.8),dl:R(.1,.35),oct:[-1,0,0,1],sub:R(.05,.25),ld:R(.1,.35),uv:[2,4,6],fx:[['Chorus',.5,.3,.6],['EQ',.4,.3,.6],['MBComp',.3,.3,.5]],tf:['Warm','Silky','Thick'],tt:['Rich','Organic','Analog'],tm:['Evolving','Sustained','Swelling'],ts:['Wide','Immersive','Spacious'],te:['Cinematic','Romantic','Hopeful']}),
 F({n:'Complete Cinematic Atmospheres',p:'Epic',inst:'Atmosphere',el:'Hybrid',real:4,w:[0,2,3],a:R(.4,.95),d:R(.6,.95),s:R(.6,1),r:R(.65,1),cut:R(.2,.7),res:R(.05,.35),fe:R(.2,.6),sp:R(.7,1),rv:R(.65,.98),dl:R(.2,.5),oct:[-1,0,0],sub:R(.1,.4),ld:R(.2,.55),uv:[4,6,7],fx:[['Parallax Well',.6,.3,.7],['Chorus',.5,.3,.6],['MBComp',.4,.3,.6],['Airglow',.3,.2,.5]],tf:['Deep','Warm','Airy'],tt:['Lush','Rich','Granular'],tm:['Evolving','Swelling','Sustained'],ts:['Immersive','Expansive','Reverberant'],te:['Cinematic','Heavenly','Mysterious']})
];
/* 100 expansion families = 10 architectures x 10 palettes. Each architecture is a different synthesis recipe;
   each palette shifts brightness, space, width, effects and emotional/spectral vocabulary. */
const ARCH=[
 F({n:'Cathedral Pads',p:'Nave',inst:'Pad',el:'Hybrid',real:0,a:R(.4,.9),d:R(.5,.9),s:R(.7,1),r:R(.6,1),cut:R(.3,.7),res:R(0,.2),fe:R(.1,.4),sp:R(.6,1),rv:R(.6,.95),dl:R(.05,.3),sub:R(.05,.25),ld:R(.05,.3),uv:[3,5,7],fx:[['Chorus',.6,.3,.7],['Parallax Well',.3,.2,.5]],tf:['Warm','Silky'],tt:['Lush','Velvety'],tm:['Swelling','Sustained'],ts:['Expansive','Reverberant'],te:['Heavenly','Peaceful']}),
 F({n:'Glass Harmonics',p:'Glint',inst:'Glass',el:'FM',real:2,w:[3,2],a:R(0,.15),d:R(.6,.95),s:R(.05,.4),r:R(.5,.95),cut:R(.55,.95),res:R(0,.25),fe:R(.1,.5),sp:R(.3,.9),rv:R(.5,.95),dl:R(.15,.45),oct:[0,1,1],ld:R(.05,.25),uv:[1,3],fx:[['Airglow',.7,.4,.8],['Comb',.2,.1,.3]],tf:['Glassy','Sparkling'],tt:['Crystalline','Metallic'],tm:['Floating','Morphing'],ts:['Wide','Reverberant'],te:['Magical','Mysterious']}),
 F({n:'Granular Clouds',p:'Nimbus',inst:'Texture',el:'Granular',real:4,w:[0,2,3],a:R(.5,.98),d:R(.6,.95),s:R(.6,1),r:R(.7,1),cut:R(.2,.7),res:R(.05,.3),fe:R(.2,.6),sp:R(.6,1),rv:R(.6,.95),dl:R(.2,.5),ld:R(.3,.7),lfo:R(.05,.6),uv:[3,6],fx:[['Parallax Well',.85,.4,.8],['AutoPan',.4,.2,.5]],tf:['Airy','Hollow'],tt:['Granular','Dusty'],tm:['Evolving','Drifting'],ts:['Immersive','Distant'],te:['Dreamy','Mysterious']}),
 F({n:'Spectral Choirs',p:'Vox',inst:'Choir',el:'Additive',real:7,w:[2,3],a:R(.3,.8),d:R(.5,.8),s:R(.7,1),r:R(.5,.9),cut:R(.4,.8),res:R(.1,.5),fe:R(.05,.35),sp:R(.5,1),rv:R(.55,.95),dl:R(.05,.25),ld:R(.1,.4),lt:'amp',lfo:R(.3,1.4),uv:[3,5,7],fx:[['Chorus',.6,.3,.6],['Airglow',.4,.2,.5],['Wah',.12,.1,.3]],tf:['Hollow','Airy'],tt:['Organic','Soft'],tm:['Breathing','Swelling'],ts:['Expansive','Immersive'],te:['Heavenly','Hopeful']}),
 F({n:'Pianoscapes',p:'Keys',inst:'Piano',el:'Hybrid',real:1,w:[3,2],a:R(0,.04),d:R(.35,.8),s:R(.05,.5),r:R(.3,.8),cut:R(.35,.8),res:R(0,.12),fe:R(.3,.7),sp:R(.15,.6),rv:R(.4,.85),dl:R(.05,.3),oct:[-1,0,0],ld:R(0,.12),uv:[1,2],vin:R(.3,.9),fx:[['TapeEcho',.3,.2,.5],['Parallax Well',.3,.2,.5],['EQ',.25,.3,.5]],tf:['Warm','Silky'],tt:['Soft','Organic'],tm:['Sustained','Floating'],ts:['Intimate','Spacious'],te:['Melancholic','Romantic']}),
 F({n:'Harp Mist',p:'Lyre',inst:'Harp',el:'Physical',real:1,w:[3,2],a:R(0,.05),d:R(.3,.7),s:R(.02,.3),r:R(.35,.8),cut:R(.45,.9),res:R(0,.15),fe:R(.2,.6),sp:R(.2,.7),rv:R(.45,.9),dl:R(.1,.4),oct:[0,0,1],ld:R(0,.1),uv:[1,2],fx:[['TapeEcho',.4,.2,.5],['Airglow',.3,.2,.5]],tf:['Crisp','Bright'],tt:['Organic','Soft'],tm:['Floating','Breathing'],ts:['Spacious','Intimate'],te:['Peaceful','Magical']}),
 F({n:'Arpeggio Gardens',p:'Bloom',inst:'Arpeggio',el:'Analog',real:0,w:[2,3,1],a:R(0,.02),d:R(.2,.5),s:R(0,.2),r:R(.35,.8),cut:R(.35,.85),res:R(.05,.4),fe:R(.3,.8),sp:R(.3,.8),rv:R(.45,.9),dl:R(.3,.5),oct:[0,0,1],ld:R(0,.15),uv:[1,3],fx:[['TapeEcho',.8,.3,.6],['Delay',.4,.2,.5]],tf:['Crisp','Glassy'],tt:['Crystalline','Analog'],tm:['Pulsing','Floating'],ts:['Wide','Spacious'],te:['Hopeful','Magical']}),
 F({n:'Halo Bass Pads',p:'Basin',inst:'Bass Pad',el:'Analog',real:3,w:[0,2,3],a:R(.2,.7),d:R(.5,.9),s:R(.7,1),r:R(.45,.9),cut:R(.08,.4),res:R(0,.3),fe:R(.1,.45),sp:R(.2,.7),rv:R(.3,.75),dl:R(0,.2),oct:[-2,-1,-1],sub:R(.35,.8),ld:R(.05,.3),uv:[1,3,5],vin:R(.5,1),fx:[['MBComp',.5,.3,.6],['EQ',.3,.3,.5]],tf:['Deep','Subby'],tt:['Rich','Analog'],tm:['Sustained','Breathing'],ts:['Immersive','Distant'],te:['Cinematic','Mysterious']}),
 F({n:'Orchestral Hybrids',p:'Tutti',inst:'Orchestral',el:'Hybrid',real:6,w:[0,2],a:R(.25,.75),d:R(.5,.8),s:R(.65,1),r:R(.45,.9),cut:R(.3,.7),res:R(0,.2),fe:R(.15,.5),sp:R(.6,1),rv:R(.45,.9),dl:R(.05,.25),oct:[-1,0,0],sub:R(.05,.3),ld:R(.1,.35),lt:'pitch',uv:[4,6,7],fx:[['Chorus',.75,.3,.7],['MBComp',.35,.3,.6]],tf:['Thick','Warm'],tt:['Rich','Organic'],tm:['Swelling','Sustained'],ts:['Expansive','Immersive'],te:['Cinematic','Hopeful']}),
 F({n:'Fable Leads',p:'Verse',inst:'Lead',el:'Wavetable',real:8,w:[0,1,2],a:R(0,.15),d:R(.3,.7),s:R(.6,1),r:R(.3,.75),cut:R(.4,.85),res:R(.05,.4),fe:R(.2,.6),sp:R(.3,.8),rv:R(.35,.85),dl:R(.2,.5),oct:[0,0,1],ld:R(.1,.4),lt:'pitch',lfo:R(3,6),uv:[2,3,4],fx:[['TapeEcho',.5,.2,.5],['Chorus',.45,.2,.5],['Phaser',.2,.2,.4]],tf:['Silky','Bright'],tt:['Creamy','Soft'],tm:['Sustained','Drifting'],ts:['Wide','Spacious'],te:['Dreamy','Hopeful']})
];
/* palette: cutoff shift, reverb shift, width multiplier, attack multiplier, vintage shift, extra fx, tag vocabulary */
const PAL=[
 {n:'Aurora',p:'Aurora',dc:.12,dr:.08,ws:1.05,as:1,fx:[['Airglow',.4,.3,.6]],tf:['Airy','Sparkling'],tt:['Crystalline'],tm:['Sweeping'],ts:['Wide'],te:['Hopeful','Magical']},
 {n:'Moonwell',p:'Moon',dc:-.15,dr:.1,ws:.95,as:1.1,fx:[['Parallax Well',.3,.2,.5]],tf:['Dark','Silky'],tt:['Velvety'],tm:['Floating'],ts:['Distant'],te:['Mysterious','Dreamy']},
 {n:'Amberlight',p:'Amber Hour',dc:-.05,dr:-.05,ws:.9,as:.9,fx:[['TapeEcho',.4,.2,.5]],tf:['Warm','Thick'],tt:['Analog','Dusty'],tm:['Breathing'],ts:['Intimate'],te:['Nostalgic','Romantic']},
 {n:'Starlit',p:'Starlit',dc:.18,dr:.12,ws:1.1,as:1,fx:[['Airglow',.5,.3,.7]],tf:['Sparkling','Bright'],tt:['Metallic','Crystalline'],tm:['Floating'],ts:['Expansive'],te:['Magical','Heavenly']},
 {n:'Velvet Dusk',p:'Dusk',dc:-.1,dr:.04,ws:1,as:1.15,fx:[['Chorus',.4,.3,.6]],tf:['Warm','Smooth'],tt:['Velvety','Creamy'],tm:['Swelling'],ts:['Spacious'],te:['Romantic','Melancholic']},
 {n:'Glacier',p:'Glacier',dc:.08,dr:.1,ws:1.05,as:1.05,fx:[['Comb',.25,.1,.3]],tf:['Glassy','Crisp'],tt:['Crystalline','Metallic'],tm:['Sustained'],ts:['Distant','Reverberant'],te:['Peaceful','Mysterious']},
 {n:'Eden',p:'Eden',dc:0,dr:0,ws:1,as:1,fx:[['Chorus',.3,.2,.5]],tf:['Silky','Smooth'],tt:['Organic','Lush'],tm:['Breathing','Drifting'],ts:['Spacious'],te:['Peaceful','Hopeful']},
 {n:'Reverie',p:'Reverie',dc:-.02,dr:.12,ws:1.1,as:1.1,fx:[['Phaser',.3,.2,.5]],tf:['Airy','Silky'],tt:['Soft','Lush'],tm:['Morphing','Drifting'],ts:['Immersive'],te:['Dreamy','Nostalgic']},
 {n:'Zenith',p:'Zenith',dc:.15,dr:.05,ws:1,as:.85,fx:[['EQ',.3,.3,.5]],tf:['Bright','Crisp'],tt:['Rich'],tm:['Sweeping','Evolving'],ts:['Wide'],te:['Cinematic','Hopeful']},
 {n:'Seraphine',p:'Seraphine',dc:.05,dr:.14,ws:1.15,as:1.05,fx:[['Airglow',.4,.3,.6],['Chorus',.3,.2,.5]],tf:['Airy','Silky'],tt:['Soft','Velvety'],tm:['Swelling','Floating'],ts:['Expansive','Reverberant'],te:['Heavenly','Peaceful']}
];
const FAMS=[];
CORE.forEach((f,i)=>FAMS.push(Object.assign({},f,{id:i,core:true,size:500,code:'C'+String(i+1).padStart(2,'0')})));
ARCH.forEach((a,ai)=>PAL.forEach((p,pi)=>{const id=20+ai*10+pi,f=Object.assign({},a);
 f.id=id;f.core=false;f.size=1000;f.code='X'+String(ai*10+pi+1).padStart(3,'0');f.n=p.n+' '+a.n;f.p=p.p+' '+a.p;
 f.cut=R(cl(a.cut[0]+p.dc,.1,.98),cl(a.cut[1]+p.dc,.2,1));f.rv=R(cl(a.rv[0]+p.dr,.02,.97),cl(a.rv[1]+p.dr,.1,1));
 f.sp=R(cl(a.sp[0]*p.ws,0,1),cl(a.sp[1]*p.ws,.1,1));f.a=R(cl(a.a[0]*p.as,0,.97),cl(a.a[1]*p.as,.01,1));
 f.fx=a.fx.concat(p.fx);f.tf=a.tf.concat(p.tf);f.tt=a.tt.concat(p.tt);f.tm=a.tm.concat(p.tm);f.ts=a.ts.concat(p.ts);f.te=a.te.concat(p.te);f.pal=p.n;f.arch=a.n;FAMS.push(f)}));
FAMS.forEach(f=>{f.hoff=f.id*37+11});
const TOTAL=FAMS.reduce((n,f)=>n+f.size,0);
/* ---------- names: 50 x 40 = 2000 combos, permuted per family so neighbours do not read alphabetically ---------- */
const AD=['Gilded','Hushed','Silver','Opal','Distant','Tender','Luminous','Faded','Sapphire','Pearl','Gossamer','Quiet','Ivory','Amber','Twilight','Sunken','Floating','Rosewater','Lunar','Velvet','Crystal','Hallowed','Slow','Weightless','Emerald','Cobalt','Golden','Misty','Radiant','Secret','Ancient','Painted','Fragile','Endless','Violet','Autumn','Winter','Summer','Spring','Northern','Southern','Eastern','Western','Celestial','Hidden','Golden Hour','Mirrored','Sleeping','Rising','Falling'];
const NO=['Garden','Harbor','Cathedral','Memory','Horizon','Lantern','Meadow','Palace','Tide','Aurora','Voyage','Canopy','Reverie','Lullaby','Orchard','Atrium','Mirage','Chapel','Veil','Echo','Cascade','Sanctuary','Daybreak','Prelude','Elegy','Observatory','Shoreline','Courtyard','Threshold','Constellation','Balcony','Waltz','Fountain','Citadel','Archive','Greenhouse','Pavilion','Lagoon','Overture','Dominion'];
const nameOf=(f,k)=>{const j=(k*1237+f.id*311)%2000;return f.p+' '+AD[j%50]+' '+NO[(j/50|0)%40]};
/* ---------- preset builder ---------- */
let FXL=[],FXS={};
const pick=(a,r)=>a[(r()*a.length)|0];
function build(f,k,full){
 const r=rng(Math.imul(f.id+1,2654435761)^Math.imul(k+1,40503)^0x9E3779B9),H=b=>halton(k+f.hoff,b);
 const o={};
 o.cut=lerp(f.cut,H(2));o.a=lerp(f.a,H(3));o.rv=lerp(f.rv,H(5));o.sp=lerp(f.sp,H(7));
 o.d=lerp(f.d,r());o.s=lerp(f.s,r());o.r=lerp(f.r,r());o.res=lerp(f.res,r());o.fe=lerp(f.fe,r());
 o.dl=lerp(f.dl,r());o.fb=.1+r()*.45;o.lfo=lerp(f.lfo,r());o.ld=lerp(f.ld,r());o.sub=lerp(f.sub,r());
 o.hum=r()*.5;o.vin=lerp(f.vin,r());o.uv=pick(f.uv,r);o.ud=lerp(f.ud,r());o.oct=pick(f.oct,r);o.lt=f.lt;
 const E=ENGR[f.real]||ENGR[0];
 o.t=[TY[pick(f.w,r)],r()<.7?E[1]:TY[pick(f.w,r)],r()<.7?E[2]:TY[pick(f.w,r)]];
 o.l=[.5+(r()-.5)*.2,.3+(r()-.5)*.14,.2+(r()-.5)*.1];
 o.on={};o.mix={};
 for(const [n,p,lo,hi] of f.fx){const on=r()<p,m=lo+(hi-lo)*r();if(on&&!o.on[n]){o.on[n]=true;o.mix[n]=m}}
 /* character masks */
 const m={freq:0,tex:0,mov:0,spa:0,emo:0,eng:0},add=(c,n)=>{const i=ix(c,n);if(i>=0)m[c]|=1<<i};
 if(o.cut<.28)add('freq','Dark');if(o.cut>.72)add('freq','Bright');if(o.cut<.55&&o.res<.3)add('freq','Warm');
 if(o.oct<=-1||o.sub>.3)add('freq','Deep');if(o.sub>.45)add('freq','Subby');if(o.cut>.6&&o.rv>.45)add('freq','Airy');
 if(f.real==2&&o.cut>.5)add('freq','Glassy');if(o.res<.12)add('freq','Smooth');if(o.uv>=4||o.sp>.75)add('freq','Thick');
 if(o.cut>.75&&o.on.Airglow)add('freq','Sparkling');if(o.a<.03&&o.cut>.6)add('freq','Crisp');if(o.t[0]=='square')add('freq','Hollow');
 if(o.cut>.45&&o.cut<.8&&o.res<.2)add('freq','Silky');
 if(o.vin>.7)add('tex','Dusty');if(o.on['Parallax Well'])add('tex','Granular');if(f.real==2)add('tex','Metallic');
 if(o.a>.2&&o.cut<.5)add('tex','Soft');if(f.real==0||f.real==3)add('tex','Analog');if([1,5,7].includes(f.real))add('tex','Organic');
 if(o.ld>.25||o.on['Parallax Well'])add('mov','Evolving');if(o.lfo<1.2&&o.ld>.1)add('mov','Breathing');if(o.a>.4)add('mov','Swelling');
 if(o.a>.2&&o.rv>.5)add('mov','Floating');if(o.on.Tremolo||o.on.AutoPan)add('mov','Pulsing');if(f.real==8||o.on.Comb)add('mov','Morphing');
 if(o.on.AutoPan||o.on.Phaser)add('mov','Drifting');if(o.fe>.6)add('mov','Sweeping');if(o.s>.8)add('mov','Sustained');
 if(o.rv<.15)add('spa','Dry');else if(o.rv<.3)add('spa','Intimate');if(o.rv>.6)add('spa','Reverberant');if(o.rv>.45)add('spa','Spacious');
 if(o.sp>.65)add('spa','Wide');if(o.rv>.7&&o.sp>.5)add('spa','Immersive');if(o.rv>.75&&o.sp>.7)add('spa','Expansive');if(o.rv>.5&&o.cut<.35)add('spa','Distant');
 for(const [c,pool] of [['freq',f.tf],['tex',f.tt],['mov',f.tm],['spa',f.ts],['emo',f.te]]){add(c,pick(pool,r));if(c=='emo')add(c,pick(pool,r))}
 add('eng',f.el);m.eng|=0;
 o.m=m;
 if(!full)return o;
 /* full parameter set used by the synth */
 const P={name:nameOf(f,k),
  o:[0,1,2].map(i=>({t:o.t[i],oct:cl(o.oct+(f.real==2&&i==2?1:0),-2,1),det:(o.sp*30+o.hum*8)*(i?1:.5),l:o.l[i]})),
  sub:o.sub,cut:o.cut,res:o.res*.8,a:o.a,r:o.r,rev:o.rv,del:cl(o.dl,0,.5),fb:o.fb,lfo:o.lfo,
  home:[r(),r()],seed:r()*1e3,on:{},mix:{},s:o.s,d:o.d,fe:o.fe,ftype:'lowpass',ld:o.ld,lt:o.lt,uv:o.uv,ud:o.ud,vol:.5};
 FXL.forEach(n=>{P.on[n]=false;P.mix[n]=.4});
 P.on.Reverb=o.rv>.005;P.on.Delay=o.dl>.01;
 for(const n in o.on){P.on[n]=true;P.mix[n]=o.mix[n]}
 P.fp={};FXL.forEach(n=>{P.fp[n]={};(FXS[n]||[]).forEach(a=>{let v=a[5];if(P.on[n]){v=cl(v+(r()-.5)*(a[3]-a[2])*.3,a[2],a[3]);if(a[4]>=1)v=Math.round(v)}P.fp[n][a[0]]=v})});
 P.palace={v:1,fam:f.id,idx:k,code:f.code,fname:f.n,dept:f.core?'Core':'Expansion',inst:f.inst,engine:f.el,real:f.real,
  tags:{freq:m.freq,tex:m.tex,mov:m.mov,spa:m.spa,emo:m.emo,eng:m.eng}};
 return P;
}
/* ---------- metadata cache (per family, lazy) ---------- */
const META=new Map();
function famMeta(id){let c=META.get(id);if(c)return c;const f=FAMS[id],n=f.size;c={freq:new Uint16Array(n),tex:new Uint16Array(n),mov:new Uint16Array(n),spa:new Uint16Array(n),emo:new Uint16Array(n),eng:new Uint16Array(n)};
 for(let k=0;k<n;k++){const m=build(f,k,false).m;for(const c2 in c)c[c2][k]=m[c2]}META.set(id,c);return c}
const decode=(c,mask)=>V[c].filter((_,i)=>mask&(1<<i));
/* ---------- search: filter by character masks / engine / instrument / text, streamed family by family ---------- */
function search(q,limit=60,from=0){
 const out=[],text=(q.text||'').toLowerCase().trim();let scanned=0,fam=from;
 for(;fam<FAMS.length&&out.length<limit;fam++){const f=FAMS[fam];
  if(q.inst&&f.inst!==q.inst)continue;if(q.eng&&f.el!==q.eng)continue;if(q.dept&&q.dept!==(f.core?'Core':'Expansion'))continue;
  const famHit=text&&(f.n+' '+f.p+' '+f.inst).toLowerCase().includes(text);
  const M=famMeta(f.id);
  for(let k=0;k<f.size&&out.length<limit;k++){scanned++;
   let ok=true;for(const c of ['freq','tex','mov','spa','emo']){const w=q[c];if(w){const bit=1<<ix(c,w);if(!(M[c][k]&bit)){ok=false;break}}}
   if(!ok)continue;if(text&&!famHit&&!nameOf(f,k).toLowerCase().includes(text))continue;
   out.push({fam:f.id,k});if(out.length>=limit){fam++;break}}}
 return{results:out,next:fam,done:fam>=FAMS.length}}
/* ---------- validation used by tools/palace_validate.js and by the in-app self-test ---------- */
function check(P){const bad=[],fin=v=>typeof v=='number'&&isFinite(v);
 const rg=(n,v,a,b)=>{if(!fin(v)||v<a||v>b)bad.push(n)};
 rg('cut',P.cut,.04,1);rg('res',P.res,0,1);rg('a',P.a,0,1);rg('d',P.d,0,1);rg('s',P.s,0,1);rg('r',P.r,0,1);rg('rev',P.rev,0,1);rg('del',P.del,0,.5);
 rg('sub',P.sub,0,1);rg('fe',P.fe,0,1);rg('ld',P.ld,0,1);rg('lfo',P.lfo,.05,8);rg('uv',P.uv,1,7);rg('ud',P.ud,0,50);
 P.o.forEach((o,i)=>{rg('o'+i+'l',o.l,.05,1);rg('o'+i+'oct',o.oct,-2,2);rg('o'+i+'det',o.det,0,40);if(!TY.includes(o.t))bad.push('o'+i+'t')});
 /* audibility guard: enough oscillator level, filter open enough, and the note must sustain or ring */
 if(P.o.reduce((s,o)=>s+o.l,0)<.5)bad.push('silent:level');
 if(P.cut<.06&&P.sub<.05)bad.push('silent:filter');
 if(P.s<.02&&P.d<.12)bad.push('silent:envelope');
 for(const n in P.on)if(P.on[n]&&FXL.indexOf(n)<0)bad.push('unknown-fx:'+n);
 if(P.on['Texture Loom'])bad.push('needs-sample');
 return bad}
const sig=(o)=>[Math.floor(o.cut*6),Math.floor(o.a*5),Math.floor(o.rv*5),Math.floor(o.sp*4),o.t[0],o.oct,Math.floor(o.s*3),Math.floor(o.d*3),Object.keys(o.on).sort().join('+')].join('|');
function validate(progress){
 const rep={total:0,designed:TOTAL,implemented:0,tested:0,failed:0,needAssets:0,remaining:0,dupNames:0,dupParams:0,families:[],failures:[]};
 const names=new Set(),hashes=new Set();
 for(const f of FAMS){const sigs=new Set(),fr={id:f.id,code:f.code,name:f.n,size:f.size,ok:0,distinctSig:0};
  for(let k=0;k<f.size;k++){const P=build(f,k,true);rep.total++;rep.implemented++;
   const bad=check(P);if(bad.length){rep.failed++;if(rep.failures.length<20)rep.failures.push({fam:f.code,k,bad});if(bad.includes('needs-sample'))rep.needAssets++}else{rep.tested++;fr.ok++}
   if(names.has(P.name))rep.dupNames++;names.add(P.name);
   const h=JSON.stringify([P.o,P.cut,P.res,P.a,P.d,P.s,P.r,P.rev,P.del,P.sub,P.fe,P.ld,P.lfo,P.uv,P.ud,P.on,P.mix].map(x=>typeof x=='number'?+x.toFixed(4):x))+f.id;
   if(hashes.has(h))rep.dupParams++;hashes.add(h);
   sigs.add(sig(build(f,k,false)))}
  fr.distinctSig=sigs.size;rep.families.push(fr);if(progress)progress(f.id,FAMS.length)}
 rep.remaining=TOTAL-rep.implemented;return rep}
function init(o){FXL=o.FXL||[];FXS=o.FXS||{}}
G.PALACE={V,FAMS,TOTAL,init,build,nameOf,famMeta,decode,search,check,validate,ENGR,
 cats:()=>FAMS.map(f=>(f.core?'':'+ ')+f.n),
 info:id=>{const f=FAMS[id];return{id,code:f.code,name:f.n,size:f.size,inst:f.inst,engine:f.el,core:f.core}},
 apply:(fam,k)=>{const f=FAMS[fam];return build(f,((k%f.size)+f.size)%f.size,true)}};
if(typeof module!=='undefined')module.exports=G.PALACE;
if(typeof document==='undefined')return;
/* ================= browser integration (UI + hooks into the existing bank selector) ================= */
const q=id=>document.getElementById(id);
const FXLg=()=>{try{return(0,eval)('FXL')}catch(e){return[]}},FXSg=()=>{try{return(0,eval)('FXS')}catch(e){return{}}};
function ready(fn){document.readyState==='loading'?document.addEventListener('DOMContentLoaded',fn):fn()}
ready(()=>{
 try{PALACE.init({FXL:FXLg(),FXS:FXSg()})}catch(e){return}
 const css=document.createElement('style');
 css.textContent='#plc-btn{position:fixed;right:10px;bottom:10px;z-index:9998;background:#1b1230;color:#e8d9ff;border:1px solid #a06bff;border-radius:20px;padding:8px 14px;font:600 12px system-ui;letter-spacing:.2em;cursor:pointer}'+
 '#plc{position:fixed;inset:0;z-index:9999;background:rgba(5,3,14,.94);color:#e8e2f5;font:13px system-ui;display:none;overflow:auto;padding:12px}#plc.on{display:block}'+
 '#plc h2{margin:0 0 8px;letter-spacing:.3em;font-size:16px;color:#d8b8ff}#plc select,#plc input,#plc button{background:#171028;color:#e8e2f5;border:1px solid #3a2a66;border-radius:6px;padding:6px 8px;font:inherit;margin:2px}'+
 '#plc .row{display:flex;flex-wrap:wrap;gap:2px;align-items:center}#plc .it{display:flex;justify-content:space-between;gap:8px;padding:7px 8px;border-bottom:1px solid #2a1f48;cursor:pointer}#plc .it:hover{background:#1d1438}'+
 '#plc small{color:#9a8fc0}#plc .tg{font-size:11px;color:#b9a6ee}#plc .st{display:grid;grid-template-columns:repeat(auto-fit,minmax(120px,1fr));gap:6px;margin:8px 0}#plc .st div{background:#140e26;border:1px solid #2a1f48;border-radius:8px;padding:6px 8px}#plc .st b{display:block;font-size:16px;color:#fff}';
 document.head.appendChild(css);
 const btn=document.createElement('button');btn.id='plc-btn';btn.textContent='PALACE';document.body.appendChild(btn);
 const pan=document.createElement('div');pan.id='plc';document.body.appendChild(pan);
 const opt=(a,ph)=>'<option value="">'+ph+'</option>'+a.map(x=>'<option>'+x+'</option>').join('');
 const insts=[...new Set(FAMS.map(f=>f.inst))].sort();
 pan.innerHTML='<div class="row"><h2>PALACE · '+TOTAL.toLocaleString()+' presets</h2><span style="flex:1"></span><button id="plc-x">Close</button></div>'+
 '<div class="row"><input id="plc-q" placeholder="Search name, family, instrument" style="flex:1;min-width:180px">'+
 '<select id="plc-emo">'+opt(V.emo,'Emotion')+'</select><select id="plc-eng">'+opt(V.eng,'Engine')+'</select><select id="plc-tex">'+opt(V.tex,'Texture')+'</select>'+
 '<select id="plc-mov">'+opt(V.mov,'Movement')+'</select><select id="plc-freq">'+opt(V.freq,'Frequency')+'</select><select id="plc-spa">'+opt(V.spa,'Space')+'</select>'+
 '<select id="plc-inst">'+opt(insts,'Instrument')+'</select><select id="plc-dept"><option value="">Core + Expansion</option><option>Core</option><option>Expansion</option></select>'+
 '<label><input type="checkbox" id="plc-fav"> Favorites</label></div>'+
 '<div class="row"><small id="plc-info"></small></div><div id="plc-list"></div><div class="row"><button id="plc-more">Load more</button><button id="plc-test">Run self-test</button></div><div id="plc-rep"></div>';
 const fav=()=>{try{return JSON.parse(localStorage['palace.fav']||'[]')}catch(e){return[]}},setFav=a=>{try{localStorage['palace.fav']=JSON.stringify(a)}catch(e){}};
 let cur=null,nextFam=0;
 const qv=()=>({text:q('plc-q').value,emo:q('plc-emo').value,eng:q('plc-eng').value,tex:q('plc-tex').value,mov:q('plc-mov').value,freq:q('plc-freq').value,spa:q('plc-spa').value,inst:q('plc-inst').value,dept:q('plc-dept').value});
 function load(fam,k,play){
  q('bank').value='5';if(typeof fillCat==='function')fillCat(5);q('fcat').value=String(fam);q('seed').value=k;cur={fam,k};
  gen();if(play)preview()}
 function preview(){if(!window.note)return;const ns=[60,64,67,71];ns.forEach((n,i)=>setTimeout(()=>window.note(n),i*60));setTimeout(()=>ns.forEach(n=>window.off(n)),1600)}
 function row(h){const f=FAMS[h.fam],nm=nameOf(f,h.k),M=famMeta(h.fam),tg=[decode('emo',M.emo[h.k]),decode('freq',M.freq[h.k])].flat().slice(0,4).join(' · ');
  const d=document.createElement('div');d.className='it';const fv=fav().includes(h.fam+':'+h.k);
  d.innerHTML='<span><b>'+nm+'</b><br><small>'+f.code+' · '+f.n+' · #'+(h.k+1)+'</small></span><span class="tg">'+tg+'<br><small>'+f.el+' · '+f.inst+'</small></span><span><button data-a="p">▶</button><button data-a="f">'+(fv?'★':'☆')+'</button></span>';
  d.onclick=e=>{const a=e.target.dataset&&e.target.dataset.a;if(a=='f'){let L=fav();const key=h.fam+':'+h.k,i=L.indexOf(key);i<0?L.push(key):L.splice(i,1);setFav(L);e.target.textContent=i<0?'★':'☆';return}load(h.fam,h.k,a=='p')};return d}
 function run(more){const L=q('plc-list');if(!more){L.innerHTML='';nextFam=0}
  if(q('plc-fav').checked){const items=fav().map(s=>{const[a,b]=s.split(':');return{fam:+a,k:+b}});items.forEach(h=>L.appendChild(row(h)));q('plc-info').textContent=items.length+' favorites';q('plc-more').style.display='none';return}
  q('plc-more').style.display='';
  const t0=performance.now(),res=PALACE.search(qv(),60,nextFam);nextFam=res.next;res.results.forEach(h=>L.appendChild(row(h)));
  q('plc-more').disabled=res.done;q('plc-info').textContent=L.children.length+' shown'+(res.done?' (end of library)':'')+' · '+Math.round(performance.now()-t0)+' ms · metadata cached for '+META.size+'/'+FAMS.length+' families'}
 ['plc-q','plc-emo','plc-eng','plc-tex','plc-mov','plc-freq','plc-spa','plc-inst','plc-dept','plc-fav'].forEach(i=>q(i).addEventListener(i=='plc-q'?'input':'change',()=>run(false)));
 q('plc-more').onclick=()=>run(true);btn.onclick=()=>{pan.classList.add('on');if(!q('plc-list').children.length)run(false)};q('plc-x').onclick=()=>pan.classList.remove('on');
 q('plc-test').onclick=()=>{const out=q('plc-rep');out.textContent='Testing...';setTimeout(()=>{const t=performance.now(),r=PALACE.validate();
  out.innerHTML='<div class="st"><div>Designed<b>'+r.designed+'</b></div><div>Implemented<b>'+r.implemented+'</b></div><div>Tested OK<b>'+r.tested+'</b></div><div>Failed<b>'+r.failed+'</b></div><div>Need assets<b>'+r.needAssets+'</b></div><div>Remaining<b>'+r.remaining+'</b></div><div>Duplicate names<b>'+r.dupNames+'</b></div><div>Duplicate params<b>'+r.dupParams+'</b></div></div><small>Parameter-level checks, '+Math.round(performance.now()-t)+' ms. This does not render audio.</small>'},30)};
 /* bank selector: Fantasy hooks so PALACE is a normal bank */
 const sel=q('bank');if(!sel.querySelector('option[value="5"]')){const o=document.createElement('option');o.value='5';o.textContent='PALACE · '+TOTAL.toLocaleString()+' presets';sel.appendChild(o)}
 G.PALACE.load=load;
});
})();
