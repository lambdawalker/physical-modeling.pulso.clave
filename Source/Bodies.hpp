// SPDX-License-Identifier: MIT
#pragma once
// Dimensions in mm. The last column is bending thickness (effective radius
// on solid rods). Catalog facts and design estimates are listed in README.
enum Family {Pair,Bore,Block,Poly,Temple,Slit};
constexpr bool rod(Family k){return k==Pair||k==Bore;}
constexpr const char* familyName(Family k){
    constexpr const char* names[]={"PAIR","BORE","WOOD","POLY","BOWL","SLIT"};
    return names[k];
}
struct ShellSize {double length,width,depth,wall;};
enum Stock {Native,Blackwood,Rosewood,Maple,Beech,Bamboo,Composite,Polymer,Padauk};
struct Material {const char* name;double tuning,life,brightness,contact,density;unsigned color;};
constexpr Material materials[]={
    {"Profile",1,1,1,1,1,0},
    {"Grenadilla",1,1,.93,.98,1200,0x583324},
    {"Rosewood",1.08,1.13,1.08,.93,865,0x9e4e33},
    {"Maple",1.13,.82,.87,1.11,680,0xe9b779},
    {"Beech",1.04,.76,.83,1.14,720,0xd29558},
    {"Bamboo",1.16,.68,1.04,.99,640,0xe7c571},
    {"Composite",1.02,1.19,1.23,.82,1280,0xe4ebdd},
    {"Polymer",.57,.51,.78,1.24,970,0x429f9b},
    {"Padauk",1.21,1.28,1.16,.95,770,0xbf5431}
};
struct Instrument {
    const char *name,*tone;
    Family kind;
    double hz,seconds,striker,air,crack,level;
    ShellSize size;
    int material;
    bool handheld;
    unsigned paint=0;
};
// Independent receiving body, beater and air resonance. Only the studio
// and log voices use peak locations from the VSCO recordings.
constexpr Instrument bells[]={
    {"LP261 Grenadilla","Dark solid pair   /   round center",Pair,1810,.202,1.047,.48,.65,1.07,{203.2,31.75,31.75,15.875},Blackwood,true},
    {"LPA211 Large","Low wood block   /   broad knock",Block,828,.156,2.84,.68,.76,1.12,{201,68,49,8},Beech,false},
    {"Pearl Medium","Yellow polymer   /   cutting pop",Poly,1190,.142,2.57,.71,1.08,1.1,{157,82,52,6},Polymer,false,0xf4bc26},
    {"African Hollow","Bored clave   /   open palm",Bore,1145,.239,1.74,.69,.68,1.05,{252,42,42,8},Rosewood,true},
    {"LP211R Standard","Rosewood   /   crisp attack",Pair,2180,.184,1.025,.53,.91,1.02,{203,25,25,12.5},Rosewood,true},
    {"Pearl High","Green polymer   /   short snap",Poly,1585,.122,2.25,.78,1.21,1.05,{157,82,52,6},Polymer,false,0x72b54c},
    {"Pearl Low","Orange polymer   /   full knock",Poly,887,.167,3.18,.62,.92,1.1,{157,82,52,6},Polymer,false,0xe96a2e},
    {"LP597 King","Composite pair   /   bright and loud",Pair,2490,.202,1.032,.51,1.34,1.22,{205,25,25,12.5},Composite,true},
    {"Maple Pocket","Short pair   /   dry tick",Pair,2740,.114,.946,.45,.93,.99,{173,22,22,11},Maple,true},
    {"Bamboo Tube","Thin bore   /   airy knock",Bore,1430,.17,1.49,.56,.91,1.04,{228,35,35,4},Bamboo,true},
    {"Concert Small","Hard maple   /   pinpoint click",Block,1740,.125,1.97,.69,1.12,1.09,{129,55,37,7},Maple,false},
    {"Concert Medium","Maple block   /   clear pitch",Block,1210,.149,2.37,.66,.94,1.1,{162,62,44,7},Maple,false},
    {"Temple Bass","Carved bowl   /   deep bloom",Temple,462,.325,3.91,.82,.4,1.08,{220,186,148,14},Rosewood,false},
    {"Temple Tenor","Carved bowl   /   woody low mid",Temple,617,.294,3.11,.85,.46,1.08,{181,158,130,12},Rosewood,false},
    {"Temple Alto","Carved bowl   /   rounded middle",Temple,778,.252,2.89,.87,.49,1.09,{158,142,115,11},Rosewood,false},
    {"Temple Treble","Carved bowl   /   high and mellow",Temple,928,.219,2.39,.88,.57,1.09,{141,130,105,10},Rosewood,false},
    {"Temple Piccolo","Carved bowl   /   bell-like high",Temple,1235,.187,2.11,.89,.64,1.11,{115,102,92,9},Rosewood,false},
    {"Studio Amber","Concert claves   /   clustered modes",Pair,2002,.397,.925,.52,.89,.88,{209,27,27,13.5},Rosewood,true},
    {"Studio Spark","Concert claves   /   bright second mode",Pair,2338,.308,.983,.47,1.42,.88,{194,24,24,12},Padauk,true},
    {"Log Drum Low","Slit bass   /   two tongues",Slit,280,.462,7.2,.66,.42,1.24,{391,174,139,18},Padauk,false},
    {"Log Drum High","Slit tenor   /   woody overtone",Slit,319,.364,4.39,.514,.51,1.19,{354,159,129,17},Padauk,false},
    {"Jam Piccolo","Small synthetic block   /   piercing",Poly,2050,.107,1.83,.76,1.31,1.08,{119,61,45,6},Polymer,false,0x47aac4},
    {"Jam Bass","Large synthetic block   /   low pop",Poly,633,.175,3.61,.58,.78,1.15,{218,99,68,8},Polymer,false,0x9957af},
    {"Songo Pair","Long beech pair   /   soft clack",Pair,1577,.136,1.109,.44,.64,1.04,{222,29,29,14.5},Beech,true}
};
constexpr int bellCount=sizeof(bells)/sizeof(*bells);
