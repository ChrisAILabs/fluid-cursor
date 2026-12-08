#pragma once
#include "json_mini.h"
#include <fstream>
#include <sstream>
#include <filesystem>
#include <mutex>

namespace fs = std::filesystem;

inline const JVal& get_presets_json() {
    static JVal P = []() {
        JVal j;
        const char* raw = R"JSON({
  "rainbow":{"mode":0,"curl":8,"gravity":220,"velocity_dissipation":1.2,"dye_dissipation":4.0,"force":600,"splat_radius":0.0014,"dye_radius":0.00014,"amount":1.0,"brightness":1.0,"colors":{"mode":"rainbow","c1":"#ff5ad1","c2":"#4fc3ff","c3":"#ffffff","cycle_speed":0.1}},
  "smoke":{"mode":1,"curl":14,"gravity":-60,"velocity_dissipation":0.6,"dye_dissipation":1.8,"force":450,"splat_radius":0.003,"dye_radius":0.0006,"amount":0.18,"brightness":0.6,"colors":{"mode":"solid","c1":"#d9dde6","c2":"#8a93a6","c3":"#ffffff","cycle_speed":0.1}},
  "fog":{"mode":1,"curl":3,"gravity":0,"velocity_dissipation":0.35,"dye_dissipation":1.0,"force":220,"splat_radius":0.009,"dye_radius":0.006,"amount":0.08,"brightness":0.45,"colors":{"mode":"solid","c1":"#c8d2e0","c2":"#9fb0c8","c3":"#ffffff","cycle_speed":0.1}},
  "fire":{"mode":2,"curl":26,"gravity":-340,"velocity_dissipation":1.0,"dye_dissipation":3.2,"force":420,"splat_radius":0.002,"dye_radius":0.0005,"amount":0.35,"brightness":1.0,"colors":{"mode":"gradient","c1":"#ff2200","c2":"#ffc400","c3":"#ffffff","cycle_speed":0.1}},
  "neon":{"mode":3,"curl":18,"gravity":0,"velocity_dissipation":0.8,"dye_dissipation":2.6,"force":700,"splat_radius":0.0016,"dye_radius":0.0004,"amount":0.3,"brightness":1.0,"colors":{"mode":"rainbow","c1":"#00e5ff","c2":"#ff00c8","c3":"#ffffff","cycle_speed":0.15}},
  "aurora":{"mode":3,"curl":6,"gravity":-60,"velocity_dissipation":0.3,"dye_dissipation":1.4,"force":350,"splat_radius":0.004,"dye_radius":0.002,"amount":0.12,"brightness":0.8,"colors":{"mode":"gradient","c1":"#36ffb0","c2":"#7b5cff","c3":"#ffffff","cycle_speed":0.08}},
  "ripples":{"mode":4,"curl":0,"gravity":0,"velocity_dissipation":1,"dye_dissipation":1,"force":1,"splat_radius":0.0004,"dye_radius":0.0004,"amount":0.12,"brightness":1.0,"wave_damping":0.985,"wave_speed":2,"colors":{"mode":"solid","c1":"#9fe8ff","c2":"#ffffff","c3":"#ffffff","cycle_speed":0.1}},
  "sakura":{"mode":5,"curl":0,"gravity":45,"velocity_dissipation":1,"dye_dissipation":1,"force":1,"splat_radius":0.001,"dye_radius":0.001,"amount":1.0,"brightness":1.0,"p_rate":0.045,"p_size":11.0,"p_life":4.0,"p_spin":2.0,"p_twinkle":14.0,"colors":{"mode":"gradient","c1":"#ffd1dc","c2":"#f48fb1","c3":"#ffffff","cycle_speed":0.1}},
  "sparkles":{"mode":6,"curl":0,"gravity":30,"velocity_dissipation":1,"dye_dissipation":1,"force":1,"splat_radius":0.001,"dye_radius":0.001,"amount":1.0,"brightness":1.0,"p_rate":0.22,"p_size":9.0,"p_life":1.1,"p_spin":1.0,"p_twinkle":16.0,"colors":{"mode":"solid","c1":"#fff1a8","c2":"#ffffff","c3":"#ffffff","cycle_speed":0.2}},
  "fireflies":{"mode":7,"curl":0,"gravity":-8,"velocity_dissipation":1,"dye_dissipation":1,"force":1,"splat_radius":0.001,"dye_radius":0.001,"amount":1.0,"brightness":1.0,"p_rate":0.03,"p_size":16.0,"p_life":3.5,"p_spin":0.0,"p_twinkle":4.0,"colors":{"mode":"solid","c1":"#d4ff6a","c2":"#ffe36a","c3":"#ffffff","cycle_speed":0.1}},
  "snow":{"mode":8,"curl":0,"gravity":70,"velocity_dissipation":1,"dye_dissipation":1,"force":1,"splat_radius":0.001,"dye_radius":0.001,"amount":1.0,"brightness":1.0,"p_rate":0.06,"p_size":7.0,"p_life":4.5,"p_spin":1.0,"p_twinkle":4.0,"colors":{"mode":"solid","c1":"#f4f8ff","c2":"#cfe3ff","c3":"#ffffff","cycle_speed":0.1}},
  "bubbles":{"mode":9,"curl":0,"gravity":-60,"velocity_dissipation":1,"dye_dissipation":1,"force":1,"splat_radius":0.001,"dye_radius":0.001,"amount":1.0,"brightness":1.0,"p_rate":0.02,"p_size":18.0,"p_life":3.0,"p_spin":0.0,"p_twinkle":4.0,"colors":{"mode":"solid","c1":"#cfefff","c2":"#ffffff","c3":"#ffffff","cycle_speed":0.1}},
  "comet":{"mode":10,"curl":0,"gravity":0,"velocity_dissipation":1,"dye_dissipation":1,"force":1,"splat_radius":0.001,"dye_radius":0.001,"amount":1.0,"brightness":1.3,"p_rate":0.5,"p_size":13.0,"p_life":0.7,"p_spin":0.0,"p_twinkle":4.0,"colors":{"mode":"rainbow","c1":"#7fd8ff","c2":"#ffffff","c3":"#ffffff","cycle_speed":0.25}},
  "galaxy":{"mode":11,"curl":0,"gravity":0,"velocity_dissipation":1,"dye_dissipation":1,"force":1,"splat_radius":0.001,"dye_radius":0.001,"amount":1.0,"brightness":1.0,"p_rate":0.12,"p_size":6.0,"p_life":2.2,"p_spin":2.5,"p_twinkle":10.0,"colors":{"mode":"layers3","c1":"#8a7dff","c2":"#ff7ad9","c3":"#ffffff","cycle_speed":0.1}},
  "lightning":{"mode":12,"curl":0,"gravity":0,"velocity_dissipation":1,"dye_dissipation":1,"force":1,"splat_radius":0.001,"dye_radius":0.001,"amount":1.0,"brightness":1.4,"p_rate":0.02,"p_size":18.0,"p_life":0.3,"p_spin":0.0,"p_twinkle":4.0,"p_width":7.0,"colors":{"mode":"solid","c1":"#8fd3ff","c2":"#ffffff","c3":"#ffffff","cycle_speed":0.1}},
  "ink":{"mode":1,"curl":18,"gravity":40,"velocity_dissipation":0.6,"dye_dissipation":0.8,"force":450,"splat_radius":0.0025,"dye_radius":0.0008,"amount":0.3,"brightness":0.9,"colors":{"mode":"solid","c1":"#0d0d18","c2":"#1a1030","c3":"#ffffff","cycle_speed":0.1}},
  "hearts":{"mode":14,"curl":0,"gravity":-50,"velocity_dissipation":1,"dye_dissipation":1,"force":1,"splat_radius":0.001,"dye_radius":0.001,"amount":1.0,"brightness":1.0,"p_rate":0.03,"p_size":12.0,"p_life":2.8,"p_spin":0.0,"p_twinkle":4.0,"colors":{"mode":"layers2","c1":"#ff4d7a","c2":"#ff9ec0","c3":"#ffffff","cycle_speed":0.1}},
  "confetti":{"mode":15,"curl":0,"gravity":260,"velocity_dissipation":1,"dye_dissipation":1,"force":1,"splat_radius":0.001,"dye_radius":0.001,"amount":1.0,"brightness":1.0,"p_rate":0.07,"p_size":8.0,"p_life":2.5,"p_spin":6.0,"p_twinkle":4.0,"colors":{"mode":"rainbow","c1":"#ff3d7f","c2":"#3dd5ff","c3":"#ffffff","cycle_speed":0.6}},
  "embers":{"mode":16,"curl":0,"gravity":-160,"velocity_dissipation":1,"dye_dissipation":1,"force":1,"splat_radius":0.001,"dye_radius":0.001,"amount":1.0,"brightness":1.6,"p_rate":0.15,"p_size":8.0,"p_life":1.6,"p_spin":0.0,"p_twinkle":4.0,"colors":{"mode":"layers3","c1":"#ff3b00","c2":"#ff8a00","c3":"#ffd36b","cycle_speed":0.1}},
  "pixels":{"mode":17,"curl":0,"gravity":40,"velocity_dissipation":1,"dye_dissipation":1,"force":1,"splat_radius":0.001,"dye_radius":0.001,"amount":1.0,"brightness":1.0,"p_rate":0.12,"p_size":5.0,"p_life":1.0,"p_spin":0.0,"p_twinkle":4.0,"colors":{"mode":"rainbow","c1":"#3dff8a","c2":"#3d8aff","c3":"#ffffff","cycle_speed":0.5}},
  "stars":{"mode":18,"curl":0,"gravity":20,"velocity_dissipation":1,"dye_dissipation":1,"force":1,"splat_radius":0.001,"dye_radius":0.001,"amount":1.0,"brightness":1.0,"p_rate":0.05,"p_size":11.0,"p_life":1.6,"p_spin":1.5,"p_twinkle":8.0,"colors":{"mode":"layers2","c1":"#ffe36a","c2":"#ffffff","c3":"#ffffff","cycle_speed":0.1}},
  "leaves":{"mode":19,"curl":0,"gravity":50,"velocity_dissipation":1,"dye_dissipation":1,"force":1,"splat_radius":0.001,"dye_radius":0.001,"amount":1.0,"brightness":1.0,"p_rate":0.035,"p_size":12.0,"p_life":4.0,"p_spin":2.0,"p_twinkle":4.0,"colors":{"mode":"layers3","c1":"#e8a33d","c2":"#d4581c","c3":"#a8b83a","cycle_speed":0.1}},
  "rain":{"mode":20,"curl":0,"gravity":900,"velocity_dissipation":1,"dye_dissipation":1,"force":1,"splat_radius":0.001,"dye_radius":0.001,"amount":1.0,"brightness":1.3,"p_rate":0.18,"p_size":12.0,"p_life":0.9,"p_spin":0.0,"p_twinkle":4.0,"p_width":2.2,"colors":{"mode":"solid","c1":"#a9d8ff","c2":"#ffffff","c3":"#ffffff","cycle_speed":0.1}},
  "plasma":{"mode":3,"curl":32,"gravity":0,"velocity_dissipation":0.7,"dye_dissipation":1.8,"force":750,"splat_radius":0.0018,"dye_radius":0.0005,"amount":0.22,"brightness":1.1,"colors":{"mode":"layers3","c1":"#ff00e6","c2":"#00e5ff","c3":"#ffffff","cycle_speed":0.1}},
  "lava":{"mode":2,"curl":10,"gravity":160,"velocity_dissipation":0.9,"dye_dissipation":1.3,"force":380,"splat_radius":0.0025,"dye_radius":0.0008,"amount":0.3,"brightness":1.0,"colors":{"mode":"layers3","c1":"#7a0a00","c2":"#ff4a00","c3":"#ffd23d","cycle_speed":0.1}},
  "toxic":{"mode":1,"curl":20,"gravity":-90,"velocity_dissipation":0.7,"dye_dissipation":1.5,"force":450,"splat_radius":0.003,"dye_radius":0.0007,"amount":0.18,"brightness":0.8,"colors":{"mode":"layers2","c1":"#2bff88","c2":"#d6ff3d","c3":"#ffffff","cycle_speed":0.1}},
  "ghost":{"mode":1,"curl":5,"gravity":-160,"velocity_dissipation":0.8,"dye_dissipation":2.4,"force":300,"splat_radius":0.003,"dye_radius":0.0012,"amount":0.2,"brightness":0.55,"colors":{"mode":"layers2","c1":"#9fb4ff","c2":"#ffffff","c3":"#ffffff","cycle_speed":0.1}},
  "ocean":{"mode":4,"curl":0,"gravity":0,"velocity_dissipation":1,"dye_dissipation":1,"force":1,"splat_radius":0.0006,"dye_radius":0.0004,"amount":0.15,"brightness":1.2,"wave_damping":0.992,"wave_speed":3,"colors":{"mode":"solid","c1":"#3ad1ff","c2":"#e8fbff","c3":"#ffffff","cycle_speed":0.1}},
  "mercury":{"mode":21,"curl":16,"gravity":40,"velocity_dissipation":0.85,"dye_dissipation":2.0,"force":520,"splat_radius":0.0022,"dye_radius":0.0007,"amount":0.32,"brightness":1.05,"colors":{"mode":"layers2","c1":"#6b768c","c2":"#eef4ff","c3":"#ffffff","cycle_speed":0.1}},
  "gold":{"mode":21,"curl":14,"gravity":20,"velocity_dissipation":0.8,"dye_dissipation":1.9,"force":480,"splat_radius":0.0024,"dye_radius":0.0007,"amount":0.34,"brightness":1.1,"colors":{"mode":"layers3","c1":"#8f5300","c2":"#ffcc33","c3":"#fff7d1","cycle_speed":0.1}},
  "frost":{"mode":22,"curl":9,"gravity":35,"velocity_dissipation":0.55,"dye_dissipation":1.4,"force":340,"splat_radius":0.0038,"dye_radius":0.0014,"amount":0.16,"brightness":0.9,"colors":{"mode":"layers2","c1":"#76c8ff","c2":"#eefaff","c3":"#ffffff","cycle_speed":0.1}},
  "oilslick":{"mode":23,"curl":22,"gravity":0,"velocity_dissipation":0.7,"dye_dissipation":1.7,"force":580,"splat_radius":0.002,"dye_radius":0.0006,"amount":0.28,"brightness":1.05,"colors":{"mode":"rainbow","c1":"#5522aa","c2":"#33ffcc","c3":"#ffffff","cycle_speed":0.15}},
  "void":{"mode":24,"curl":24,"gravity":0,"velocity_dissipation":0.9,"dye_dissipation":2.2,"force":520,"splat_radius":0.0022,"dye_radius":0.0006,"amount":0.35,"brightness":1.1,"colors":{"mode":"layers2","c1":"#7b2cff","c2":"#ffcf4d","c3":"#ffffff","cycle_speed":0.1}},
  "butterflies":{"mode":25,"curl":0,"gravity":-18,"velocity_dissipation":1,"dye_dissipation":1,"force":1,"splat_radius":0.001,"dye_radius":0.001,"amount":1.0,"brightness":1.15,"p_rate":0.028,"p_size":14.0,"p_life":3.2,"p_spin":0.4,"p_twinkle":8.0,"colors":{"mode":"layers2","c1":"#ff75d8","c2":"#66e8ff","c3":"#ffffff","cycle_speed":0.15}},
  "prism":{"mode":26,"curl":0,"gravity":15,"velocity_dissipation":1,"dye_dissipation":1,"force":1,"splat_radius":0.001,"dye_radius":0.001,"amount":1.0,"brightness":1.2,"p_rate":0.06,"p_size":11.0,"p_life":1.9,"p_spin":2.8,"p_twinkle":12.0,"colors":{"mode":"layers2","c1":"#64e8ff","c2":"#ff75f0","c3":"#ffffff","cycle_speed":0.2}},
  "feathers":{"mode":27,"curl":0,"gravity":32,"velocity_dissipation":1,"dye_dissipation":1,"force":1,"splat_radius":0.001,"dye_radius":0.001,"amount":1.0,"brightness":1.0,"p_rate":0.025,"p_size":15.0,"p_life":4.4,"p_spin":0.5,"p_twinkle":4.0,"colors":{"mode":"layers2","c1":"#ffffff","c2":"#ffdca8","c3":"#ffffff","cycle_speed":0.1}},
  "arcane":{"mode":28,"curl":0,"gravity":0,"velocity_dissipation":1,"dye_dissipation":1,"force":1,"splat_radius":0.001,"dye_radius":0.001,"amount":1.0,"brightness":1.25,"p_rate":0.022,"p_size":22.0,"p_life":1.3,"p_spin":1.6,"p_twinkle":6.0,"colors":{"mode":"layers2","c1":"#ff9a2e","c2":"#fff0a8","c3":"#ffffff","cycle_speed":0.1}},
  "halo":{"mode":29,"curl":0,"gravity":0,"velocity_dissipation":1,"dye_dissipation":1,"force":1,"splat_radius":0.001,"dye_radius":0.001,"amount":1.0,"brightness":1.2,"p_rate":0.02,"p_size":10.0,"p_life":2.4,"p_spin":3.2,"p_twinkle":10.0,"colors":{"mode":"layers2","c1":"#ffe47a","c2":"#7ae8ff","c3":"#ffffff","cycle_speed":0.15}}
})JSON";
        json_parse(raw, j);
        return j;
    }();
    return P;
}

inline const JVal& get_meta_json() {
    static JVal M = []() {
        JVal j;
        const char* raw = R"JSON({
  "effects":[
    {"group":"Fluid","key":"rainbow","name":"Rainbow edges","desc":"Thin smoke; only its edges glow in rainbow colours, like a soap film.","mode":0},
    {"group":"Fluid","key":"smoke","name":"Smoke","desc":"Soft lit smoke that rises a little and curls.","mode":1},
    {"group":"Fluid","key":"fog","name":"Fog","desc":"Wide, slow, pale fog that spreads out.","mode":1},
    {"group":"Fluid","key":"fire","name":"Fire","desc":"Flames that rise: dark at the edge, then colour 1, colour 2, white-hot in the middle.","mode":2},
    {"group":"Fluid","key":"lava","name":"Lava","desc":"Heavy, slow fire colours that sink down.","mode":2},
    {"group":"Fluid","key":"neon","name":"Neon ink","desc":"Bright glowing ink that swirls.","mode":3},
    {"group":"Fluid","key":"plasma","name":"Plasma","desc":"Fast, very curly glowing ink in 3 colours.","mode":3},
    {"group":"Fluid","key":"aurora","name":"Aurora","desc":"Long soft glowing curtains, like the northern lights.","mode":3},
    {"group":"Fluid","key":"toxic","name":"Toxic","desc":"Green-yellow smoke that rises.","mode":1},
    {"group":"Fluid","key":"ghost","name":"Ghost","desc":"Faint pale wisps that rise fast and vanish.","mode":1},
    {"group":"Fluid","key":"ink","name":"Dark ink","desc":"Dark ink clouds. Made for white / light pages; on a dark page you see almost nothing.","mode":1},
    {"group":"Fluid","key":"mercury","name":"Liquid mercury","desc":"Glossy chrome liquid metal with bright reflections.","mode":21},
    {"group":"Fluid","key":"gold","name":"Molten gold","desc":"Warm liquid gold with rich amber and white highlights.","mode":21},
    {"group":"Fluid","key":"frost","name":"Frost mist","desc":"Crystalline icy mist that shimmers on the edges.","mode":22},
    {"group":"Fluid","key":"oilslick","name":"Oil slick holo","desc":"Metallic holographic rainbow sheen.","mode":23},
    {"group":"Fluid","key":"void","name":"Cosmic void","desc":"Dark gravitational core with a glowing violet-gold rim.","mode":24},
    {"group":"Water","key":"ripples","name":"Water ripples","desc":"Rings on a water surface; only the light on the waves shows.","mode":4},
    {"group":"Water","key":"ocean","name":"Ocean","desc":"Bigger, longer blue waves.","mode":4},
    {"group":"Particles","key":"sakura","name":"Sakura petals","desc":"Pink petals fall slowly, sway and turn.","mode":5},
    {"group":"Particles","key":"leaves","name":"Autumn leaves","desc":"Orange, red and green leaves fall and turn.","mode":19},
    {"group":"Particles","key":"sparkles","name":"Sparkles","desc":"Small 4-point stars twinkle and fade fast.","mode":6},
    {"group":"Particles","key":"stars","name":"Stars","desc":"5-point stars that twinkle.","mode":18},
    {"group":"Particles","key":"fireflies","name":"Fireflies","desc":"Glowing dots that wander and pulse.","mode":7},
    {"group":"Particles","key":"embers","name":"Embers","desc":"Small hot sparks that rise and flicker.","mode":16},
    {"group":"Particles","key":"snow","name":"Snow","desc":"Snowflakes fall and sway.","mode":8},
    {"group":"Particles","key":"rain","name":"Rain","desc":"Thin rain streaks fall fast.","mode":20},
    {"group":"Particles","key":"bubbles","name":"Bubbles","desc":"Soap bubbles with rainbow skin; they float and pop.","mode":9},
    {"group":"Particles","key":"hearts","name":"Hearts","desc":"Hearts float up and rock.","mode":14},
    {"group":"Particles","key":"confetti","name":"Confetti","desc":"Colour strips jump up, tumble and fall.","mode":15},
    {"group":"Particles","key":"pixels","name":"Pixels","desc":"Retro square pixels in a trail.","mode":17},
    {"group":"Particles","key":"comet","name":"Comet trail","desc":"A thin glowing line behind the mouse.","mode":10},
    {"group":"Particles","key":"galaxy","name":"Galaxy swirl","desc":"Tiny stars turn around the mouse.","mode":11},
    {"group":"Particles","key":"lightning","name":"Lightning","desc":"Short electric bolts jump from the mouse.","mode":12},
    {"group":"Particles","key":"butterflies","name":"Glow butterflies","desc":"Tiny glowing butterflies flap and flutter away.","mode":25},
    {"group":"Particles","key":"prism","name":"Prism shards","desc":"Faceted glowing crystal diamonds that catch the light and spin.","mode":26},
    {"group":"Particles","key":"feathers","name":"Floating feathers","desc":"Soft luminous feathers drift and sway slowly.","mode":27},
    {"group":"Particles","key":"arcane","name":"Arcane rings","desc":"Glowing geometric magic seals that rotate and fade behind the mouse.","mode":28},
    {"group":"Particles","key":"halo","name":"Orbiting halo","desc":"Glowing starlets orbit smoothly around the mouse.","mode":29}
  ],
  "combos":[
    {"key":"dragonfire","name":"Dragonfire","desc":"Rising fire fluid + hot floating embers + firework clicks.","base":"fire","extra":["embers"],"click_effect":"firework"},
    {"key":"starlight","name":"Starlight","desc":"Northern lights aurora + twinkling stars + glowing rings.","base":"aurora","extra":["stars"],"click_effect":"ring"},
    {"key":"arcanestorm","name":"Arcane storm","desc":"Cosmic void + rotating arcane rings + electric lightning clicks.","base":"void","extra":["arcane"],"click_effect":"lightning"},
    {"key":"sakura_breeze","name":"Sakura breeze","desc":"Soft frost mist + drifting sakura petals + heart pop clicks.","base":"frost","extra":["sakura"],"click_effect":"heart_pop"},
    {"key":"molten_halo","name":"Molten halo","desc":"Molten gold liquid + orbiting starlet halo + firework clicks.","base":"gold","extra":["halo"],"click_effect":"firework"},
    {"key":"prism_dream","name":"Prism dream","desc":"Oil slick holo + spinning prism shards + soap bubbles.","base":"oilslick","extra":["prism","bubbles"],"click_effect":"ring"}
  ],
  "sliders":{
    "fluid":[
      {"label":"Amount","key":"amount","lo":0.02,"hi":3.0,"log":true,"help":"How much smoke each mouse move adds. Higher = thicker."},
      {"label":"Brightness","key":"brightness","lo":0.1,"hi":3.0,"log":true,"help":"How strong the colour shows on the screen."},
      {"label":"Fade speed","key":"dye_dissipation","lo":0.1,"hi":10.0,"log":true,"help":"How fast it disappears. Low = long trail, high = short trail."},
      {"label":"Swirl","key":"curl","lo":0.0,"hi":60.0,"log":false,"help":"How much it curls into small whirls. 0 = smooth."},
      {"label":"Rise / sink","key":"gravity","lo":-600.0,"hi":600.0,"log":false,"help":"Left = the smoke rises (like fire). Right = it sinks."},
      {"label":"Push","key":"force","lo":20.0,"hi":1500.0,"log":true,"help":"How hard the mouse pushes the smoke. Higher = it flies farther."},
      {"label":"Brush size","key":"dye_radius","lo":0.00005,"hi":0.02,"log":true,"help":"Width of the smoke the mouse paints."},
      {"label":"Push size","key":"splat_radius","lo":0.0002,"hi":0.03,"log":true,"help":"Width of the area the mouse pushes."},
      {"label":"Calm down","key":"velocity_dissipation","lo":0.05,"hi":5.0,"log":true,"help":"How fast the motion stops. Low = it keeps moving."}
    ],
    "particles":[
      {"label":"Amount","key":"amount","lo":0.1,"hi":6.0,"log":true,"help":"How many come out. Higher = more."},
      {"label":"Size","key":"p_size","lo":3.0,"hi":60.0,"log":true,"help":"Size of each one, in pixels. Lightning: the bolt length."},
      {"label":"Life","key":"p_life","lo":0.2,"hi":12.0,"log":true,"help":"Seconds before each one fades."},
      {"label":"Fall / rise","key":"gravity","lo":-600.0,"hi":900.0,"log":false,"help":"Right = they fall. Left = they rise."},
      {"label":"Spin","key":"p_spin","lo":0.0,"hi":8.0,"log":false,"help":"How fast they turn. Galaxy: how fast the swirl turns."},
      {"label":"Twinkle","key":"p_twinkle","lo":1.0,"hi":40.0,"log":true,"help":"Blink / pulse speed (sparkles, stars, fireflies, galaxy)."},
      {"label":"Rate","key":"p_rate","lo":0.002,"hi":1.0,"log":true,"help":"How many per pixel of mouse move (Amount multiplies it)."},
      {"label":"Line width","key":"p_width","lo":1.0,"hi":20.0,"log":true,"help":"Lightning and rain only: the line width."},
      {"label":"Brightness","key":"brightness","lo":0.1,"hi":3.0,"log":true,"help":"How strong it shows."}
    ],
    "ripples":[
      {"label":"Amount","key":"amount","lo":0.01,"hi":1.0,"log":true,"help":"How deep each drop is. Higher = stronger waves."},
      {"label":"Brightness","key":"brightness","lo":0.1,"hi":3.0,"log":true,"help":"How strong the light on the waves shows."},
      {"label":"Drop size","key":"splat_radius","lo":0.00005,"hi":0.005,"log":true,"help":"Width of each drop."},
      {"label":"Wave life","key":"wave_damping","lo":0.95,"hi":0.999,"log":false,"help":"Right = the waves travel farther before they stop."},
      {"label":"Wave speed","key":"wave_speed","lo":1,"hi":6,"log":false,"help":"How fast the waves move."}
    ]
  },
  "color_help":{
    "rainbow":"The colours change all the time. 'Colour speed' sets how fast.",
    "solid":"1 colour (colour 1).",
    "gradient":"It swings between colour 1 and colour 2. 'Colour speed' sets how fast.",
    "layers2":"Thin outer parts = edge colour, thick inner parts = core colour. Particles: the 2 colours mix.",
    "layers3":"Outside to inside: edge, middle, core. Particles: the 3 colours mix."
  }
})JSON";
        json_parse(raw, j);
        return j;
    }();
    return M;
}

inline JVal make_default_cfg() {
    JVal c = JVal::obj();
    c["preset"] = "rainbow";
    c["params"] = *get_presets_json().get("rainbow");
    c["screens"] = "all";
    c["click_burst"] = true;
    c["click_ring"] = true;
    c["click_effect"] = "ring";
    c["extra_layers"] = JVal::arr();
    c["keep_on_monitor"] = true;
    c["idle_stop_seconds"] = 10;
    c["hide_after_seconds"] = 120;
    c["pause_on_fullscreen"] = true;
    c["dye_resolution"] = 1024;
    c["sim_resolution"] = 128;
    c["ripple_resolution"] = 512;
    c["pressure_iterations"] = 20;
    return c;
}

struct AppPaths {
    fs::path res_dir;
    fs::path data_dir;
    fs::path cfg_path;
    fs::path quit_flag;

    void init() {
        wchar_t buf[MAX_PATH]{};
        GetModuleFileNameW(nullptr, buf, MAX_PATH);
        res_dir = fs::path(buf).parent_path();
        wchar_t* lad = nullptr;
        size_t len = 0;
        if (_wdupenv_s(&lad, &len, L"LOCALAPPDATA") == 0 && lad) {
            data_dir = fs::path(lad) / L"FluidCursor";
            free(lad);
        } else {
            data_dir = res_dir;
        }
        std::error_code ec;
        fs::create_directories(data_dir, ec);
        cfg_path = data_dir / L"config.json";
        quit_flag = data_dir / L".quit";
    }
};

inline AppPaths PATHS;
inline std::mutex CFG_MTX;

inline JVal normalize_cfg(const JVal& user) {
    JVal cfg = make_default_cfg();
    if (user.isObj()) {
        for (auto& kv : user.o) cfg.o[kv.first] = kv.second;
    }
    std::string pk = cfg.str("preset", "rainbow");
    if (!get_presets_json().has(pk)) { pk = "rainbow"; cfg["preset"] = pk; }
    JVal base = *get_presets_json().get(pk);
    JVal p = base;
    if (auto* up = cfg.get("params"); up && up->isObj()) {
        for (auto& kv : up->o) {
            if (kv.first == "colors" && kv.second.isObj()) {
                JVal cols = *base.get("colors");
                for (auto& ck : kv.second.o) cols.o[ck.first] = ck.second;
                if (!cols.has("c3")) cols["c3"] = "#ffffff";
                p["colors"] = cols;
            } else {
                p.o[kv.first] = kv.second;
            }
        }
    }
    if (!p.has("colors")) p["colors"] = *base.get("colors");
    if (!p["colors"].has("c3")) p["colors"]["c3"] = "#ffffff";
    cfg["params"] = p;
    // Normalize extra_layers (up to 2 extra layers, each with its own preset + params)
    JVal cleanExtra = JVal::arr();
    if (auto* ex = cfg.get("extra_layers"); ex && ex->isArr()) {
        for (size_t i = 0; i < ex->a.size() && cleanExtra.a.size() < 2; ++i) {
            const JVal& item = ex->a[i];
            if (!item.isObj()) continue;
            std::string ek = item.str("preset", "");
            if (!get_presets_json().has(ek)) continue;
            JVal ebase = *get_presets_json().get(ek);
            JVal ep = ebase;
            if (auto* eup = item.get("params"); eup && eup->isObj()) {
                for (auto& kv : eup->o) {
                    if (kv.first == "colors" && kv.second.isObj()) {
                        JVal cols = *ebase.get("colors");
                        for (auto& ck : kv.second.o) cols.o[ck.first] = ck.second;
                        if (!cols.has("c3")) cols["c3"] = "#ffffff";
                        ep["colors"] = cols;
                    } else ep.o[kv.first] = kv.second;
                }
            }
            if (!ep.has("colors")) ep["colors"] = *ebase.get("colors");
            if (!ep["colors"].has("c3")) ep["colors"]["c3"] = "#ffffff";
            JVal outItem = JVal::obj();
            outItem["preset"] = ek;
            outItem["params"] = ep;
            cleanExtra.a.push_back(std::move(outItem));
        }
    }
    cfg["extra_layers"] = cleanExtra;
    if (!cfg.has("click_effect")) cfg["click_effect"] = cfg.boolean("click_ring", true) ? "ring" : "none";
    return cfg;
}

inline JVal read_cfg_file() {
    std::lock_guard<std::mutex> lk(CFG_MTX);
    std::ifstream f(PATHS.cfg_path, std::ios::binary);
    if (!f) {
        JVal def = make_default_cfg();
        std::ofstream o(PATHS.cfg_path, std::ios::binary);
        if (o) o << def.dump();
        return def;
    }
    std::ostringstream ss; ss << f.rdbuf();
    JVal u;
    if (!json_parse(ss.str(), u)) return make_default_cfg();
    return normalize_cfg(u);
}

inline void write_cfg_file(const JVal& cfg) {
    std::lock_guard<std::mutex> lk(CFG_MTX);
    fs::path tmp = PATHS.cfg_path;
    tmp += L".tmp";
    {
        std::ofstream o(tmp, std::ios::binary);
        o << cfg.dump();
    }
    std::error_code ec;
    fs::rename(tmp, PATHS.cfg_path, ec);
    if (ec) {
        fs::remove(PATHS.cfg_path, ec);
        fs::rename(tmp, PATHS.cfg_path, ec);
    }
}
