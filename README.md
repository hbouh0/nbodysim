# N-Body Gravity Simulation

An interactive 2D N-body gravitational and elastic collision simulation built with C++20 and SFML 3.

## Features
- Real-time gravitational attraction and collisions
- Velocity Verlet integration with live energy conservation tracking
- Interactive GUI controls for gravity (`G`), time scale, body count, force vectors and collision damping
- Barnes-Hut algorithm for gravitational force calculations

## Build & Run
```bash
cmake -B build
cmake --build build
./build/bin/main
```

## Future improvements
- Increase energy precision
- Replace velocity verlet with RK4
- Increase GUI functionality
- 3D Free space with camera