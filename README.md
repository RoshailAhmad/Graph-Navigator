<div align="center">

# 🚢 Graph Navigator

**A maritime route planner in C++ that models a global shipping network as a graph, finds the fastest, cheapest and multi-stop routes between ports, and draws them on an interactive world map**

![C++](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)
![SFML](https://img.shields.io/badge/SFML-2.5.1-8CC445?logo=sfml&logoColor=white)
![Visual Studio](https://img.shields.io/badge/Visual%20Studio-project-5C2D91?logo=visualstudio&logoColor=white)
![Data Structures](https://img.shields.io/badge/Data%20Structures-built%20from%20scratch-orange)

[Overview](#-overview) •
[Features](#-features) •
[How it works](#-how-it-works) •
[Data structures](#-data-structures) •
[Installation](#-installation) •
[Usage](#-usage)

</div>

---

## 🌍 Overview

Shipping companies run thousands of voyages between ports every month, each with its own date, departure time, arrival time, price and carrier. Finding the best way to get from one port to another, especially when there's no direct ship, is a graph problem.

**Graph Navigator** loads **150 real-style voyages between 40 world ports**, operated by **10 shipping companies** (Maersk Line, MSC, COSCO, Evergreen, Hapag-Lloyd and others), and lets you:

- search direct and connecting routes for a date
- find the **fastest** or **cheapest** route between two ports
- build and edit your own **multi-stop route**
- filter routes by your preferences: carrier, ports to avoid, storm regions and minimum layover time
- book a voyage and manage ships waiting to dock at a port

Everything is shown in **SFML windows**: a world map with ports and routes, hover details, booking confirmations and a docking queue view.

All the core data structures (linked list, queue, stack and min-heap) are **written from scratch**, without the C++ standard library containers.

---

## ✨ Features

| | Feature | What it does |
|---|---|---|
| 🔎 | **Direct routes** | Lists every direct voyage between two ports on or after a chosen date, and draws them on the map. |
| 🔀 | **Connecting routes** | Finds every route with stops between two ports, where each next ship leaves after the previous one arrives. |
| ⏱️ | **Fastest route** | Searches all paths and picks the one with the shortest total travel time, including waiting time between ships. |
| 💲 | **Cheapest route** | Searches all paths and picks the one with the lowest total cost. |
| 🧭 | **Multi-leg route builder** | You choose the stops. The program finds the cheapest valid ship for each leg in date order, and you can add, insert or remove stops. |
| ⚙️ | **Travel preferences** | Only show certain carriers, avoid specific ports, avoid storm-affected regions, and set a minimum layover time between ships. |
| 🎫 | **Booking** | Book a voyage for a number of passengers, with total cost and a booking reference, shown in a confirmation window. |
| ⚓ | **Docking queue** | Simulates ships arriving at a port with limited docking slots. Ships wait in a first-come, first-served queue. |
| 🕸️ | **Subgraph generator** | Shows only part of the network, filtered by **company**, **weather** (storm regions) or **maximum cost**. |
| 🗺️ | **Interactive map** | Ports are placed on a world map. Hover over a route to see its carrier, date, times and cost. |

---

## ⚙️ How it works

### The network as a graph

```mermaid
flowchart LR
    A[(Routes.txt<br/>150 voyages)] --> B[RouteParser]
    B --> C[Graph<br/>adjacency list]
    C --> D[🔎 Direct / connecting routes]
    C --> E[⏱️ Fastest route]
    C --> F[💲 Cheapest route]
    C --> G[🧭 Multi-leg builder]
    C --> H[🕸️ Subgraph filter]
    D & E & F & G & H --> I[🗺️ SFML map windows]
```

- **Ports are vertices** (40 of them).
- **Voyages are directed edges.** Each edge stores the destination, date, departure time, arrival time, cost and shipping company.
- The graph is stored as an **adjacency list**: a linked list of ports, where each port holds a linked list of its outgoing voyages.

Each line of `Routes.txt` is one voyage:
```
Origin   Destination  Date        Depart  Arrive  Cost   Company
Karachi  Oslo         26/12/2024  20:30   00:30   5902   Evergreen
```

### Finding routes

```mermaid
flowchart TD
    S[Start at origin port] --> N{For each voyage<br/>leaving this port}
    N --> T{Leaves after I arrive<br/>+ layover time?}
    T -- No --> N
    T -- Yes --> P{Matches preferences?<br/>carrier, avoided ports,<br/>storm regions}
    P -- No --> N
    P -- Yes --> V{Port already<br/>visited on this path?}
    V -- Yes --> N
    V -- No --> D{Reached the<br/>destination?}
    D -- Yes --> R[Record route<br/>keep it if best so far]
    D -- No --> S2[Move to the next port<br/>and repeat]
    S2 --> N
    R --> B[Backtrack and try<br/>other voyages]
```

The searches use **depth-first search with backtracking**:
- a **visited** list stops the search from going round in circles
- when searching connecting routes, a ship only counts as a connection if it leaves **after** the previous one arrives, plus the chosen layover time
- **fastest route** compares total time in minutes, including waiting time at ports
- **cheapest route** compares the total cost across all legs
- **connecting routes** prints every valid path found

<details>
<summary><b>Why depth-first search instead of Dijkstra?</b></summary>
<br>

Dijkstra's algorithm assumes the cost of an edge never changes. Here it does: whether a ship can be used depends on **when you arrive at the port**, because you can only take ships that leave after you get there. That makes it a time-dependent problem. With 40 ports and 150 voyages, an exhaustive search with backtracking is fast enough, and it guarantees the best valid route under all the date, layover and preference rules.

</details>

<details>
<summary><b>The docking queue</b></summary>
<br>

Each port has a limited number of docking slots (2 by default). When ships arrive, the first ones take the free slots and the rest wait in a **queue**, first come, first served. The SFML docking window shows which ships are docked and which are waiting.

</details>

---

## 🧱 Data structures

Implemented from scratch in [`DataStructures.h`](DataStructures.h), as templates:

| Structure | Used for |
|---|---|
| **Linked list** | The graph's ports and each port's voyages, multi-leg route stops, preference lists and search paths |
| **Queue** | Ships waiting to dock at a port |
| **Stack** | Last-in, first-out storage |
| **Min-heap** | Priority queue (smallest value first) |

The graph itself, the route search and all the SFML windows are in [`main.cpp`](main.cpp).

<details>
<summary><b>Main classes</b></summary>
<br>

| Class | Purpose |
|---|---|
| `Graph` | The shipping network: ports, voyages and all route searches |
| `RouteParser` | Reads voyages from `Routes.txt` |
| `MultiLegRoute` | A route with stops chosen by the user |
| `RouteVisualization` | World map showing routes, with hover details |
| `SubgraphVisualization` | Map of a filtered part of the network |
| `SFMLMenu`, `SFMLPreferencesMenu`, `SFMLRegistration` | Menus and user registration |
| `SFMLBookingConfirmation` | Booking summary window |
| `SFMLDockingQueueWindow` | Docked and waiting ships at a port |
| `SFMLMessageBox`, `SFMLLoadingWindow` | Messages and loading screen |

</details>

---

## 🚀 Installation

**Requirements:** Windows, Visual Studio 2019 or later with the **Desktop development with C++** workload, and **SFML 2.5.1** (Visual C++ 15, 64-bit).

1. **Clone the repository**
   ```bash
   git clone https://github.com/RoshailAhmad/Graph-Navigator.git
   ```
2. **Download SFML 2.5.1** from [sfml-dev.org](https://www.sfml-dev.org/download/sfml/2.5.1/) (the *Visual C++ 15 (2017) - 64-bit* version) and unzip it, for example to `C:\SFML-2.5.1`.
3. **Open `data-structures.vcxproj`** in Visual Studio.
4. **Point the project to SFML.** Go to **Project → Properties** (with *All Configurations* and *x64* selected):
   - **C/C++ → General → Additional Include Directories:** `C:\SFML-2.5.1\include`
   - **Linker → General → Additional Library Directories:** `C:\SFML-2.5.1\lib`
5. **Copy the SFML DLLs** from `C:\SFML-2.5.1\bin` next to the built `.exe`, or into the project folder: `sfml-graphics`, `sfml-window` and `sfml-system`. Use the files ending in `-d` for Debug builds.
6. Make sure `Routes.txt` and `arial.ttf` are in the working directory (the project folder), then set the platform to **x64** and press **F5**.

<details>
<summary><b>Build with g++ instead (Linux or MinGW)</b></summary>
<br>

```bash
g++ -std=c++20 main.cpp -o graph-navigator -lsfml-graphics -lsfml-window -lsfml-system
./graph-navigator
```
On Linux, install SFML first, for example with `sudo apt install libsfml-dev`.

</details>

---

## 🎮 Usage

The main menu has these options:

1. Search direct routes
2. Search connecting routes
3. Book a route
4. Find shortest route (by time)
5. Find cheapest route (by cost)
6. Find multi-leg route
7. Manage docking queue
8. Generate subgraph (filter)

**Try this:** set a preference first, for example only **MaerskLine** ships with a 2-hour layover, then search connecting routes from **Karachi** to **Oslo**. Only routes that match your preferences are shown, and they're drawn on the map.

**Ports include:** Karachi, Mumbai, Chittagong, Colombo, Dubai, Abu Dhabi, Doha, Jeddah, Singapore, Shanghai, Hong Kong, Busan, Tokyo, Osaka, Sydney, Cape Town, Durban, Istanbul, Rotterdam, Hamburg, London, Oslo, New York, Los Angeles, Vancouver and more. In `Routes.txt` and in the program, names are written without spaces, for example `HongKong` and `NewYork`.

---

## 📁 Project structure

```
Graph-Navigator/
├── main.cpp                  # graph, route searches, SFML windows, menus
├── DataStructures.h          # linked list, queue, stack, min-heap
├── Routes.txt                # 150 voyages between 40 ports
├── arial.ttf                 # font used by the SFML windows
└── data-structures.vcxproj   # Visual Studio project
```

---

## 👤 Author

**Roshail Ahmad**, BS Software Engineering, FAST NUCES Islamabad
