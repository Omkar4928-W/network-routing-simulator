# Network Routing Simulator (C++)

A clean **Network Routing Simulator** in **C++17** using **OOP + DSA**.  
Implements **Dijkstra** and **Bellman-Ford** to compute shortest paths in an undirected network graph.
Includes **router/link failure simulation**, **save/load topology**, and **Graphviz DOT export**.

---

## ✨ Features
- Add/remove routers and links (undirected).
- Compute shortest path using:
  - **Dijkstra** (fast; non-negative weights)
  - **Bellman-Ford** (handles negative weights; detects negative cycles)
- Disable/enable routers and links (failure simulation).
- Save/load topology from a simple text file.
- Export the current (UP view) topology to **Graphviz DOT**.
- Simple, robust CLI menu.

---

## 🛠 Build & Run

### Using g++
```bash
g++ -std=c++17 -O2 -o routing_sim main.cpp
./routing_sim
```

### Using CMake
```bash
cmake -S . -B build
cmake --build build --config Release
./build/routing_sim
```

---

## 📖 Quick Demo (once running)

1. **List topology**  
   Enter: `5`

2. **Find shortest path (Dijkstra) from A to D**  
   Enter: `6` then `A D`

3. **Disable a link and recompute**  
   Enter: `10` then `C E`  
   Enter: `6` then `A D`

4. **Save topology**  
   Enter: `12` then `topo1.txt`

5. **Export DOT and render with Graphviz**  
   Enter: `14` then `topology.dot`  
   Then run (outside program):  
   ```bash
   dot -Tpng topology.dot -o topology.png
   ```

---

## 💾 Topology File Format

Lines:
```
ROUTER <name>
LINK <A> <B> <cost>
DOWN_ROUTER <name>
DOWN_LINK <A> <B>
```
Example:
```
ROUTER A
LINK A B 5
DOWN_LINK A B
```

Load via menu **13**.

---

## 📂 Sample Topologies

### `topo1.txt` (small with a failure)
```
ROUTER A
ROUTER B
ROUTER C
ROUTER D
LINK A B 4
LINK A C 2
LINK C D 5
LINK B D 10
DOWN_LINK C D
```

### `topo2.txt` (medium)
```
ROUTER A
ROUTER B
ROUTER C
ROUTER D
ROUTER E
ROUTER F
LINK A B 4
LINK A C 2
LINK B C 5
LINK B D 10
LINK C E 3
LINK E D 4
LINK D F 11
```

---

## 🚀 Extensions (ideas)
- QoS-aware costs (latency, bandwidth).
- Web API (Crow/Pistache).
- Unit tests with Catch2.
- Live visualization.

---

## 📜 License
MIT — see `LICENSE`.
