// Retractable plug housing - concept sketch (OpenSCAD). NOT validated against any device jack.
// Export STL: openscad -o retractable_plug.stl retractable_plug.scad
// Standard 3.5 mm TRS plug: barrel dia 3.5, insertion length ~ 14 mm.
// IDEA: plug body slides on a spring-loaded carriage (travel = travel_mm). Fully
// inserted => jack detect-switch actuated (DETECT). Partially retracted => plug
// contacts still touch but detect-switch is released (BYPASS). Tune on real hardware.

$fn = 64;
plug_d      = 3.5;    // plug barrel diameter
plug_len    = 14;     // exposed length when extended
travel_mm   = 2.5;    // slide travel (measure on target device jack!)
wall        = 1.6;
body_w      = 16;
body_l      = 40;
body_h      = 12;

module plug_stub() { cylinder(d=plug_d, h=plug_len); }   // placeholder for real TRS plug

module housing() {
  difference() {
    translate([-body_w/2, -body_h/2, 0]) cube([body_w, body_h, body_l]);
    // sliding bore for plug carriage
    translate([0,0,-0.1]) cylinder(d=plug_d + 2*wall + 0.4, h=body_l/2);
    // cable exit
    translate([0,0,body_l-8]) cylinder(d=4.2, h=10);
    // slider thumb slot
    translate([-1.5, body_h/2 - wall - 0.1, 6]) cube([3, wall + 0.2, 16]);
    // detent hole for DETECT/BYPASS marker
    translate([body_w/2 - 0.1, 0, 14]) rotate([0,90,0]) cylinder(d=2, h=wall+0.2);
  }
}

housing();
translate([0,0,-plug_len + travel_mm]) %plug_stub();   // ghost plug, extended
