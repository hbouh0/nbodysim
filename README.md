# N-Body Gravity Simulation

An interactive 2D N-body gravitational and elastic collision simulation built with C++20 and SFML 3.

## Features
- Real-time gravitational attraction and elastic collisions
- Velocity Verlet integration with live energy conservation tracking
- Interactive GUI controls for gravity (`G`), time scale, body count, and force vectors

## Build & Run
```bash
cmake -B build
cmake --build build
./build/bin/main
```

## Future improvements
- Increase energy precision
- Replace velocity verlet with RK4
- Implement Barnes-Hut gravitational forces calculation
- Increase GUI functionality
- 3D Free space with camera