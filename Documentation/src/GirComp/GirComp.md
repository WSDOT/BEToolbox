GirComp {#gircomp}
=====================
GirComp computes the geometric section properties of built-up, rolled, or general steel section with a composite concrete slab.

## Defining a Composite Steel Girder
The composite steel girder section is comprised of a steel girder and a cast in place concrete deck. The steel girder can be modeled as a built-up plate girder, a rolled section, or a general section. Defining each of these girder section types is described below.

### Built-up Section
A built-up section consists of three rectangular steel plates; top flange, bottom flange, and web. The flange plates are defined by their width and thickness. The web plate is defined by its thickness and depth. 
![](builtup.png)

To define a built-up section
1. Select "Built-up" in the Type column of the input grid ![](builtup_option.png)
2. Enter the Web, Top Flange, and Bottom Flange dimensions in the input grid ![](builtup_dimensions.png)

### Rolled Sections
A rolled section is a standard AISC W-shape. To define a rolled section
1. Select "Rolled" in the Type column of the input grid ![](rolled_option.png)
2. Select a shape from the Shape column of the input grid ![](rolled_shape.png)

### General Sections
A general section does not have any specific shape. A general section is defined by its cross sectional area, moment of inertia, depth, and interface width with the deck slab.
To define a general section

1. Select "General" in the Type column in the input grid ![](general_option.png)
2. Enter the section properties of the shape ![](general_dimensions.png)

## Defining the Composite Slab
The composite slab is defined by its width, thickness, and the depth of the slab haunch. The width of the slab haunch is taken to be equal to the width of the top flange of the girder.
![](composite_slab.png)

To define the composite slab
1. Define the girder shape as described above
2. Enter the slab dimensions in the input grid ![](slab_dimensions.png)

## Material Properties
The material properties are defined by the ratio of the girder and slab moduli of elasticity, also known as the modular ratio (N = Egirder/Eslab). Three modular ratios can be defined and transformed section properties are computed for each ratio.

The different modular ratios are used to simulate the age adjusted modulus of the slab concrete. 

> The age adjusted modulus is a convenient technique for modelling the effect of creep. The age adjusted modulus is computed as Eadj = E/(1+Y)

To input the modular ratios
1. Compute the desired modular ratios
2. Enter the modular ratios in the input grid ![](modular_ratios.png)

## Computing Section Properties
Press the [Update] button to cause the section properties to be computed.

The main window will list the section properties for the basic girder and the composite properties for each of the modular ratios.

The computed section properties are:

Property | Description
---------|---------------
I | Moment of Inertia
Ig | Moment of inertia of girder
Ic | Moment of inertia of composite section
Yt-steel | Location of the centroid from the top of the steel girder
Yt-slab | Location of the centroid from the top of the slab
Yb | Location of the centroid from the bottom of the girder section
St | Section modulus for the top of the girder
Sb | Section modulus for the bottom of the girder
Sslab | Section modulus for the top of the slab
Q Slab | First moment of area of the slab
Q Slab + Top Flange | First moment of area of the top flange and slab
Q Bot Flange | First moment of area of the bottom flange

## Computing Stresses
The composite properties are reported twice, because steel and concrete have a different modulus of elasticity:
* **For steel**: the slab is transformed to steel. Use these properties for stresses in the girder.
* **For concrete**: the girder is transformed to concrete. Use these properties for stresses in the slab. They are N times larger.

The section moduli are Sslab = Ic/Yt-slab, St = Ic/Yt-steel, and Sb = Ic/Yb, with Ic for the same material.

M is a moment carried by the composite section, with the properties for the N of that load.

Stress | Equation
-------|---------
Steel, top of girder | M/St for steel
Steel, bottom of girder | M/Sb for steel
Concrete, top of slab | M/Sslab for concrete
Concrete, at the top of the girder | M/St for concrete

Don't mix the two. The stress in the steel is N times M/S for concrete, and the stress in the concrete is M/S for steel divided by N.

Loads that are placed before the slab hardens are carried by the girder alone. Use the properties of the girder for them, and add the stresses of all loads. The slab is assumed to be uncracked.

Q is for steel. The shear flow is VQ/Ic, with Ic for steel.

> Earlier versions of GirComp only reported Ic, St and Sb for concrete, without saying so. Those values had to be divided by N to compute a stress in the steel.

### Example
A W44X335 with an 84 in by 7 in slab, G = 0.5 in, and N = 8:

Property | For steel | For concrete
---------|-----------|-------------
Ic (in^4) | 59976.65 | 479813.22
Sslab, top of slab (in^3) | - | 26182.75
St, top of girder (in^3) | 5540.29 | 44322.32
Sb, bottom of girder (in^3) | 1807.92 | 14463.33

Yt-slab = 18.33 in, Yt-steel = 10.83 in, Yb = 33.17 in

A moment of 1000 k-ft (12000 k-in) gives 12000/1807.92 = 6.64 ksi in the bottom of the girder, and 12000/26182.75 = 0.46 ksi in the top of the slab.
