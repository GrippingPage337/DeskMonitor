// DeskMonitor case: a wedge that holds the 2.4" display + EC11 module on a face
// tilted back toward you, and the ESP32-S3 dev board lying behind it, with room
// for Dupont jumper wires between them.
//
// Open in OpenSCAD, use Window > Customizer to change numbers, pick a part,
// then F6 (render) and File > Export > STL.
//
// The display-module and dev-board numbers are best guesses from seller
// listings. Measure yours and fix the [Display module] and [ESP32-S3 board]
// sections, then print part = "fit_test" first (about 20 minutes) and hold the
// module against it before printing the case.
//
// Parts and how to print them (no supports needed):
//   shell     front face + sides + top. Prints face-down, so the screen
//             window comes out smooth.
//   base      floor + back wall, holds the ESP32 board. Prints floor-down.
//   clamps    4 small tabs that hold the display module against the face.
//   fit_test  a thin plate with the face's holes, to check the module fits.
// Hardware: 8 x M3 screws, about 8-10 mm long (self-tapping, or ordinary M3
// screws, which cut their own thread in PLA/PETG).

/* [What to show] */
part = "assembly"; // [assembly, cutaway, exploded, shell, base, clamps, fit_test, print_all]
// Draw the module, dev board and wires' space in the assembly views
show_electronics = true;

/* [Viewing angle] */
// How far the screen leans back from vertical. About 35 faces your eyes when it sits 50-70 cm away on a desk and you're seated.
tilt = 35; // [10:1:60]

/* [Case] */
wall = 2.4;
// Thickness of the face around the screen
panel_t = 2.4;
top_t = 2.4;
floor_t = 2.4;
// Gap between parts that slide together
fit = 0.3;
// Space between the top of the module and the top edge of the face
top_margin = 6;
// Height of the face below the module. 0 = work it out so wires can leave a header on the module's bottom edge.
chin = 0;
// Depth of the case, front to back. 0 = work it out from the parts.
depth = 0;
// Round the case's front and top edges
edge_r = 3;
// Slots in the back wall for air
vents = true;
// Measure your normally-open momentary switch. Set to zero for a plain roof.
blackout_d = 7.2;
// X position along the roof, in percent of its width
blackout_x = 74; // [15:1:85]

/* [Display module: measure yours] */
// Circuit board size, seen from the front with the screen on the left
pcb_w = 79;
pcb_h = 43.2;
pcb_t = 1.6;
// Glass: [x, y, width, height] from the board's bottom-left corner
glass = [1.2, 0.25, 60.3, 42.7];
// Height of the glass's front surface above the board
glass_z = 4.2;
// Lit pixels: [x, y, width, height] from the board's bottom-left corner
active = [4.4, 3.25, 48.96, 36.72];
// Extra opening around the lit pixels
window_margin = 0.6;
// Encoder shaft centre [x, y]
enc = [70.5, 29];
// Encoder body (EC11 is 12 mm square)
enc_body = 12.2;
// K0 button centre [x, y]
k0 = [70.5, 11];
// K0 switch body (12 for a 12x12 switch, 6 for a 6x6)
k0_body = 12.2;
// Which edge the pin header is on, seen from the front
header_edge = "bottom"; // [bottom, top, left, right]
// Space behind the board for the header and plugged-in jumper wires
wire_room = 26;

/* [Module clamps] */
post_d = 7;
// How far each clamp reaches over the board's edge
clamp_reach = 2.5;
clamp_t = 3;
// Clamp heights up the board's left and right edges, from its bottom
clamp_y = [7, 36];

/* [ESP32-S3 board: measure yours] */
esp_l = 69;
esp_w = 26;
esp_pcb_t = 1.6;
// Height of the board above the floor. 24 leaves room for jumper plugs on pins that point down.
esp_lift = 24;
// Which side wall the USB-C ports face
usb_side = "right"; // [right, left]
// How far the USB-C ports stick out past the board's end
usb_overhang = 0.8;
// Opening for the USB-C plug(s): [width, height]
usb_cut = [24, 9];
// Height of the ports' centre above the board's top surface
usb_z = 1.6;

/* [Screws] */
// Hole that an M3 screw threads into
screw_pilot = 2.6;
// Hole that an M3 screw passes through
screw_clear = 3.4;

/* [Hidden] */
$fn = 48;
T = tilt;
// Depth of the stack in front of the board's back, from the face's outer surface.
stack = panel_t + glass_z + pcb_t;
side_room = 0.6 + post_d + 1;
W = pcb_w + 2 * (side_room + wall);
mx = wall + side_room;                       // module's left edge on the face
// Chin: the module's bottom-back corner, or wires from a bottom header, must clear the floor.
chin_wires = header_edge == "bottom" ? wire_room : 0;
chin_auto = (floor_t + 3 + sin(T) * (stack + chin_wires)) / cos(T) - (header_edge == "bottom" ? 2 : 0);
CHIN = chin > 0 ? chin : max(14, ceil(chin_auto));
L = CHIN + pcb_h + top_margin;                // face length up the slope
H = L * cos(T);                               // case height
// The ESP32 sits behind the module and its wire space at the height of its top.
esp_top = floor_t + esp_lift + esp_pcb_t + 3.5;
wire_back = stack + wire_room;
esp_front_min = (esp_top + sin(T) * wire_back) / cos(T) * sin(T) + cos(T) * wire_back + 3;
D = depth > 0 ? depth : ceil(esp_front_min + esp_w + 1 + wall);
// ESP32 position: across the width, USB end against a side wall.
esp_y0 = D - wall - 1 - esp_w;
usb_x_end = usb_side == "right" ? W - wall - 0.5 - usb_overhang : wall + 0.5 + usb_overhang;
esp_x0 = usb_side == "right" ? usb_x_end - esp_l : usb_x_end;
// Screws joining base and shell: through the side walls into tabs on the base.
tab_y = [ceil((panel_t + sin(T) * 14) / cos(T)) + 14, esp_y0 - 8];
tab_z = floor_t + 5;

echo(str("Case: ", W, " wide x ", D, " deep x ", round(H * 10) / 10, " tall, face tilted ", T, " degrees"));
echo(str("Chin ", CHIN, " mm; screen centre ", round(cos(T) * (CHIN + active[1] + active[3] / 2)), " mm above the desk"));

// Face frame: X across, Y up the face from its bottom edge, Z out of the face.
// The face's outer surface is Z = 0; the inside of the case is Z < 0.
function face_m() = [[1, 0, 0, 0], [0, sin(T), -cos(T), 0], [0, cos(T), sin(T), 0], [0, 0, 0, 1]];
module on_face() multmatrix(face_m()) children();
module on_module() on_face() translate([mx, CHIN, 0]) children();   // board's bottom-left, Z=0 at face
pcb_front = -(stack - pcb_t);   // Z of the board's front surface
pcb_back = -stack;

// ---------------------------------------------------------------------------
// Shell

module profile_outer() {
  polygon([[0, 0], [L * sin(T), H], [D, H], [D, 0]]);
}
module profile_inner() {
  // Lines parallel to the face (panel_t in) and the top (top_t down), open at the bottom and back.
  zt = H - top_t;
  yf = function(z) (panel_t + sin(T) * z) / cos(T);
  polygon([[yf(-20), -20], [yf(zt), zt], [D + 20, zt], [D + 20, -20]]);
}
module prism(x0, x1) {
  translate([x0, 0, 0]) rotate([90, 0, 90]) linear_extrude(x1 - x0) children();
}
module rounded_outer() {
  // Round the edge where the face meets the top; keep the bottom and back square so the base fits.
  prism(0, W) union() {
    offset(r = edge_r) offset(delta = -edge_r) profile_outer();
    intersection() {
      profile_outer();
      union() {
        square([D, H / 2]);
        translate([D - 10, 0]) square([10, H]);
      }
    }
  }
}

switch_x = W * blackout_x / 100;
switch_y = (L * sin(T) + D - wall) / 2;
module shell() {
  difference() {
    union() {
      difference() {
        rounded_outer();
        prism(wall, W - wall) profile_inner();
      }
      posts();
    }
    face_cuts();
    if (blackout_d > 0) {
      assert(switch_y > L*sin(T) + blackout_d/2 + edge_r && min(switch_x,W-switch_x) > wall+blackout_d/2,
             "Move or resize the top switch to clear the walls");
      translate([switch_x,switch_y,H-top_t-1]) cylinder(d=blackout_d,h=top_t+2);
    }
    // Screw holes through the side walls, countersunk outside.
    for (y = tab_y, s = [0, 1]) {
      translate([s ? W : 0, y, tab_z]) rotate([0, s ? -90 : 90, 0]) {
        translate([0, 0, -1]) cylinder(d = screw_clear, h = wall + 2);
        translate([0, 0, -0.01]) cylinder(d1 = screw_clear + 3.2, d2 = screw_clear, h = 1.6);
      }
    }
    // USB-C opening.
    translate([usb_side == "right" ? W - wall - 1 : -1, esp_y0 + esp_w / 2,
               floor_t + esp_lift + esp_pcb_t + usb_z])
      rotate([0, 90, 0]) linear_extrude(wall + 2)
        offset(r = 2) square([usb_cut[1] - 4, usb_cut[0] - 4], center = true);
  }
}

// Window, encoder and K0 openings in the face.
module face_cuts() {
  on_module() {
    a = active;
    m = window_margin;
    // Screen window with a 45 degree bevel, so the view isn't cut off at an angle.
    hull() {
      translate([a[0] - m, a[1] - m, -panel_t - 0.01]) cube([a[2] + 2 * m, a[3] + 2 * m, 0.01]);
      translate([a[0] - m - panel_t, a[1] - m - panel_t, 0.01])
        cube([a[2] + 2 * (m + panel_t), a[3] + 2 * (m + panel_t), 0.01]);
    }
    // Encoder and K0 bodies pass through square holes.
    for (p = [[enc, enc_body], [k0, k0_body]])
      translate([p[0][0], p[0][1], 0]) cube([p[1] + 0.6, p[1] + 0.6, 4 * panel_t + 2], center = true);
  }
}

// Posts beside the board's left and right edges, for the clamps.
function post_xy() = [for (y = clamp_y, s = [0, 1])
  [s ? pcb_w + 0.6 + post_d / 2 : -0.6 - post_d / 2, y, s]];
module posts() {
  on_module() for (p = post_xy())
    translate([p[0], p[1], pcb_back]) difference() {
      cylinder(d = post_d, h = -pcb_back - 0.01);
      // Stop short of the face so the screw doesn't show.
      translate([0, 0, -1]) cylinder(d = screw_pilot, h = -pcb_back - 0.8 + 1 - 0.8);
    }
}

// ---------------------------------------------------------------------------
// Clamp tabs: a screw through the post end, a foot pressing on the board's back.

module clamp() {
  len = post_d / 2 + 0.6 + clamp_reach + 1;
  difference() {
    hull() {
      cylinder(d = post_d, h = clamp_t);
      translate([len - 1, -3, 0]) cube([1, 6, clamp_t]);
    }
    translate([0, 0, -1]) cylinder(d = screw_clear, h = clamp_t + 2);
  }
}
module clamps_placed() {
  on_module() for (p = post_xy())
    translate([p[0], p[1], pcb_back]) mirror([0, 0, 1]) rotate([0, 0, p[2] ? 180 : 0]) clamp();
}
module clamps_flat() {
  for (i = [0:3]) translate([i * (post_d + 12), 0, 0]) clamp();
}

// ---------------------------------------------------------------------------
// Base: floor, back wall, ESP32 supports, screw tabs.

module base() {
  x0 = wall + fit;
  x1 = W - wall - fit;
  difference() {
    union() {
      // Floor, cut along the inside of the face.
      difference() {
        translate([x0, 0, 0]) cube([x1 - x0, D, floor_t]);
        on_face() translate([-1, -50, -panel_t - fit]) cube([W + 2, L + 100, 50]);
      }
      // Back wall, under the top.
      translate([x0, D - wall, 0]) cube([x1 - x0, wall, H - top_t - fit]);
      // Screw tabs against the side walls.
      for (y = tab_y, s = [0, 1])
        translate([s ? x1 - 5 : x0, y - 6, 0]) cube([5, 12, tab_z + 5]);
      esp_supports();
    }
    for (y = tab_y, s = [0, 1])
      translate([s ? x1 + 1 : x0 - 1, y, tab_z]) rotate([0, s ? -90 : 90, 0]) cylinder(d = screw_pilot, h = 6);
    if (vents)
      for (i = [-2:2])
        translate([W / 2 + i * 12, D + 1, H * 0.62]) rotate([90, 0, 0])
          linear_extrude(wall + 2) offset(r = 1.5) square([0.01, 21], center = true);
  }
}

// The board's ends rest on two ledges between its pin rows; the far end clips
// under a lip, and the USB end is held by the opening in the side wall.
module esp_supports() {
  yc = esp_y0 + esp_w / 2;
  lw = 14;                                 // ledge width, between the pin rows
  top = floor_t + esp_lift;
  usb_x = usb_side == "right" ? esp_x0 + esp_l : esp_x0;
  far_x = usb_side == "right" ? esp_x0 : esp_x0 + esp_l;
  dir = usb_side == "right" ? 1 : -1;      // +1: the far end is at smaller x
  // USB-end ledge.
  translate([usb_x - dir * 6, yc - lw / 2, 0]) mirror([dir < 0 ? 1 : 0, 0, 0]) cube([6, lw, top]);
  // Far-end ledge, wall and lip.
  translate([far_x, yc, 0]) mirror([dir < 0 ? 1 : 0, 0, 0]) {
    translate([0, -lw / 2, 0]) cube([6, lw, top]);
    translate([-fit - 2, -lw / 2, 0]) cube([2, lw, top + esp_pcb_t + 2.2]);
    // Lip with a sloped top so the board snaps under it.
    translate([-fit - 2, -lw / 2, top + esp_pcb_t + fit])
      hull() {
        cube([2, lw, 1.9]);
        translate([2, 0, 0]) cube([fit + 0.8, lw, 0.6]);
      }
  }
}

// ---------------------------------------------------------------------------
// Fit test: the face's openings and the clamp posts on a thin plate, with a rim
// around where the board goes.

module fit_test() {
  t = 1.6;
  difference() {
    translate([mx - 10, -5, 0]) cube([pcb_w + 20, pcb_h + 10, t]);
    translate([mx, 0, t]) {
      a = active;
      m = window_margin;
      translate([a[0] - m, a[1] - m, -5]) cube([a[2] + 2 * m, a[3] + 2 * m, 10]);
      for (p = [[enc, enc_body], [k0, k0_body]])
        translate([p[0][0], p[0][1], 0]) cube([p[1] + 0.6, p[1] + 0.6, 10], center = true);
    }
  }
  // Rim just outside the board outline, and the posts' footprints.
  translate([mx, 0, t]) {
    difference() {
      translate([-1.2, -1.2, 0]) cube([pcb_w + 2.4, pcb_h + 2.4, 1.2]);
      translate([-0.2, -0.2, -1]) cube([pcb_w + 0.4, pcb_h + 0.4, 5]);
    }
    for (p = post_xy()) translate([p[0], p[1], 0]) difference() {
      cylinder(d = post_d, h = 1.2);
      translate([0, 0, -1]) cylinder(d = screw_pilot, h = 5);
    }
  }
}

// ---------------------------------------------------------------------------
// Stand-ins for the electronics, to check clearances (not printed).

module display_module() {
  on_module() {
    color("#2b3a67") translate([0, 0, pcb_back]) cube([pcb_w, pcb_h, pcb_t]);
    color("#111") translate([glass[0], glass[1], pcb_front]) cube([glass[2], glass[3], glass_z - 0.01]);
    color("#1d2b53") translate([active[0], active[1], pcb_front + glass_z - 0.05]) cube([active[2], active[3], 0.06]);
    // EC11: body, bushing, shaft, knob.
    translate([enc[0], enc[1], pcb_front]) {
      color("#555") translate([-6, -6, 0]) cube([12, 12, 6.5]);
      color("#bbb") cylinder(d = 7, h = 11.5);
      color("#ddd") cylinder(d = 6, h = 21.5);
      color("#999") translate([0, 0, 9]) cylinder(d = 17, h = 13);
    }
    translate([k0[0], k0[1], pcb_front]) {
      color("#333") translate([-6, -6, 0]) cube([12, 12, 3.5]);
      color("#111") cylinder(d = 11.5, h = 7.3);
    }
    // Pin header and jumper plugs on the back.
    hx = header_edge == "left" ? 2.5 : header_edge == "right" ? pcb_w - 2.5 : pcb_w / 2;
    hy = header_edge == "bottom" ? 2.5 : header_edge == "top" ? pcb_h - 2.5 : pcb_h / 2;
    vertical = header_edge == "left" || header_edge == "right";
    translate([hx, hy, pcb_back]) rotate([0, 0, vertical ? 90 : 0]) {
      color("#222") translate([-15.24, -1.27, -2.5]) cube([30.48, 2.54, 2.5]);
      color("#c33", 0.8) translate([-15.24, -1.27, -16.5]) cube([30.48, 2.54, 14]);
    }
  }
}

module esp_board() {
  z = floor_t + esp_lift;
  translate([esp_x0, esp_y0, z]) {
    color("#1e1e1e") cube([esp_l, esp_w, esp_pcb_t]);
    // Module can at the far end, USB ports at the USB end.
    far = usb_side == "right" ? 2 : esp_l - 20;
    color("#c8c8c8") translate([far, (esp_w - 18) / 2, esp_pcb_t]) cube([18, 18, 3.2]);
    ux = usb_side == "right" ? esp_l - 7.5 + usb_overhang : -usb_overhang;
    for (dy = [-5.5, 5.5]) color("#aaa") translate([ux, esp_w / 2 + dy - 4.5, esp_pcb_t]) cube([7.5, 9, 3.2]);
    // Pins down, with jumper plugs on them.
    for (y = [1.27, esp_w - 1.27])
      translate([3, y - 1.27, 0]) {
        color("#222") translate([0, 0, -2.5]) cube([esp_l - 6, 2.54, 2.5]);
        color("#36c", 0.8) translate([0, 0, -16.5]) cube([esp_l - 6, 2.54, 14]);
      }
  }
}

// ---------------------------------------------------------------------------

module assembly(explode = 0) {
  color("#f2efe9") shell();
  color("#e2ddd4") translate([0, 0, -explode]) base();
  color("#ffa300") translate([0, -explode * 0.4, explode * 0.2]) clamps_placed();
  if (show_electronics) {
    if (blackout_d > 0) translate([switch_x,switch_y,H]) color("#2d3337") {
      translate([0,0,-top_t-9]) cylinder(d=blackout_d+3,h=9);
      translate([0,0,-top_t]) cylinder(d=blackout_d-0.3,h=top_t+2);
      translate([0,0,2]) cylinder(d=blackout_d+1,h=3);
    }
    translate([0, -explode * 0.4, explode * 0.2]) display_module();
    translate([0, 0, -explode]) esp_board();
  }
}

module print_shell() {
  // Face down: undo the tilt, then turn the face onto the bed.
  rotate([180, 0, 0]) multmatrix([[1, 0, 0, 0], [0, sin(T), cos(T), 0], [0, -cos(T), sin(T), 0], [0, 0, 0, 1]]) shell();
}

if (part == "assembly") assembly();
else if (part == "exploded") assembly(45);
else if (part == "cutaway") difference() {
  assembly();
  translate([-1, -60, -1]) cube([W * 0.5 + 1, D + 120, H + 60]);
}
else if (part == "shell") print_shell();
else if (part == "base") base();
else if (part == "clamps") clamps_flat();
else if (part == "fit_test") fit_test();
else if (part == "print_all") {
  print_shell();
  translate([0, 20, 0]) base();
  translate([0, -L - 25, 0]) clamps_flat();
}
