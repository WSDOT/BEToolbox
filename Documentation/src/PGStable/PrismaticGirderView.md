Prismatic Girder {#pgstable_prismatic_girder_view}
=====================
A prismatic girder has constant section properties.

## Girder Properties
Define the girder section properties. Use the drop down list to select a girder or select "Defined girder properties" to enter the girder properties.

Item | Description
-----|------------------
Height | Overall height
Wtf | Top width
Wbf | Bottom width
Area | Cross sectional area
Ix | Moment of inertia about the horizontal centroidal axis
Iy | Moment of inertia about the vertical centroidal axis
Ytop | Location of the centroid measured down from the top of the girder
Xleft | Location of the centroid measured from the extreme left edge of the girder
Precamber | Camber that is constructed into the girder (this is not the natural camber caused be girder self-weight and prestressing)
L | Girder length

## Stress Points
Stress points define where girder stresses are computed.

Item | Description
-----|----------------
Compute from Properties | Computes top left, top right, bottom left, and bottom right using Height, Wtf, Wbf, and Ytop dimensions
Explicitly Define | Explicitly enter the coordinates of the top left, top right, bottom left, and bottom right corners of the girder. The origin is at the centroid of the section. This option is intended to be used for asymmetric girders.

## Materials & Dead Loads
The self weight of the girder is computed from the section properties and the unit weight with reinforcement. Additional dead loads can be modeled.

Item | Description
-----|----------------
Unit Weight | Unit weight of concrete used to compute modulus of elasticity
Unit Weight with Reinforcement | Unit weight of concrete and reinforcement. Used to compute dead load.
Normalweight/Lightweight Concrete | Indicate the type of concrete used.
K1 | Averaging factor used when computing the modulus of elasticity
K2 | Bounding factor used when computing the modulus of elasticity

### Additional Dead Loads
Additional dead loads are modeld as discrete point loads. These loads could represent the weight of cast in place diaphragms.

Use the [+] and [-] buttoms to add and delete additional dead loads.

Item | Description
-----|----------------
X | Location of the load measured from the left end of the girder
P | Magnitude of the load (positive values for downward/gravity loads)

## Wind Characteristics
Enter the girder drag coefficient. This coefficient is used for computing wind pressure loading per LRFD 3.8.3.1. The Florida Department of Transportation has undertaken a significant amount of research to establish the following guidance for horizontal drag:
* Cd = 2.2 for I-shaped girders with no deck forms in place
* Cd = 1.5 for U-shaped girders with no deck forms in place

## Top Reinforcement Along Entire Segment
Define rows of longitudinal reinforcement along the top of the girder. This reinforcement is to solely used for computation of the total resistant tensile force required to use the higher allowable tensile stress limit at temporary conditions. Refer to LRFD 5.9.2.3b (LRFD 10th edition or later) for details.

The cover is measured from the top of the girder to the bar. The higher limit applies to the face in tension, and only the reinforcement on that side of the girder is counted. The reinforcement defined here has no effect when only the bottom of the girder is in tension.

### Maximum Reinforcement Cover to Always Resist Tension force
Reinforcement located within this cover value will always be used to resist the tension force as described in C5.9.2.3.1b when the top of the girder is in tension, even if the bar itself is below the tension zone.

## Prestress Arrangement
The prestressing may be defined with a Simplified or Detailed arrangement. A simplified arrangement consists of parameters that describe the location of the prestressing force as well as a prestress transfer length. The prestressing force is defined on the Lifting and Hauling views. In a detailed arrangement, the location and magnitude of the prestressing force is defined at discrete locations along the girder. This is accomplished in the Lifting and Hauling views.

Use the drop down list to select the Prestressing Arrangement

Item | Description
-----|----------------
Simplified | A simplified prestressing arrangement will be used
Detailed | A detailed prestressing arrangement will be used

### Simplifed Arrangement Parameters

Item | Description
-----|----------------
ex | Lateral eccentricty of prestressing force (typically zero)
Prestress Transfer Length | Length from the ends of the girder that the prestress force is increased from zero to its full value. It is the same for lifting, hauling, and one end seated. In a detailed arrangement, the effective prestress that you enter already includes the transfer, and stresses are also computed at this location.
Ys (E) | Location of the straight strands
Yh1 (Fo) | Location of the harped strands at the end of the girder
Yh2 (Fcl) | Location of the harped strands at the harp point
Harp Point | Location of the harped point as a fraction of the girder length. Enter a value less than or equal to 0.5
Yts | Location of the temporary strands

> NOTE: E, Fo, and Fcl are dimensions found on WSDOT standard girder sheets.
