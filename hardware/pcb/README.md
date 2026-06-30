# PCB Layout

KiCad PCB layout files will be placed here in Phase 5.

## Form Factor Options

### Option A: Ring Segment PCB
- A curved PCB arc that sits at the inner diameter of the adapter body
- Maximizes use of available ring space
- Complex shape — higher PCB cost, requires impedance-matched flex routing
- Antenna coil can be a separate flexible PCB ring

### Option B: Small Rectangular PCB (Preferred for Prototype)
- ~25 × 30 mm rectangular PCB
- Sits flat inside the adapter body, offset to one side
- Standard FR4 process, cheap from JLCPCB/OSHPark
- NFC coil on a separate small flex/PCB ring wired to it

## Critical Mechanical Constraint

> ⚠️ **Flange focal distance must be maintained exactly.**
>
> Praktica B flange distance: **44.70 mm**
> Sony E-Mount flange distance: **18.00 mm**
>
> The PCB and all components must fit within the adapter body without altering
> the optical path length. Total adapter thickness budget:
> 44.70 − 18.00 = **26.70 mm** (same as a standard dumb adapter).
>
> Max component height above PCB surface: depends on cavity in adapter body,
> typically **3–5 mm** with a modified commercial adapter.

## Layer Stack (planned)
- 2-layer FR4 (sufficient for this design)
- Top: signal + power routing
- Bottom: ground plane + NFC coil traces (if integrated)
- Min trace width: 0.2 mm signal, 0.5 mm power
