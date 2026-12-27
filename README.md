<div align="center">

# 🚢 Graph Navigator

**A maritime route planner. Pick two of 40 world ports and watch the fastest and cheapest voyages sail across an illustrated sea chart.**

![JavaScript](https://img.shields.io/badge/Web-plain%20JavaScript-F7DF1E?logo=javascript&logoColor=black)
![C++](https://img.shields.io/badge/Desktop-C%2B%2B20-00599C?logo=cplusplus&logoColor=white)
![SFML](https://img.shields.io/badge/SFML-2.5.1-8CC445?logo=sfml&logoColor=white)
![Data Structures](https://img.shields.io/badge/Data%20Structures-built%20from%20scratch-orange)

[![Graph Navigator in action](docs/preview.webp)](docs/demo.mp4)

**[▶ Watch the full demo with sound](docs/demo.mp4)**

[Features](#-features) •
[Screenshots](#-screenshots) •
[Run it](#-run-the-web-version) •
[How it works](#%EF%B8%8F-how-it-works) •
[Data structures](#-data-structures) •
[Desktop version](#%EF%B8%8F-desktop-version)

</div>

---

## 🌍 Overview

Shipping companies run many voyages between ports, each with its own date, times, price and carrier. Finding the best way from one port to another, especially when no direct ship exists, is a graph problem.

Graph Navigator models **150 voyages between 40 ports**, run by **10 shipping companies**, as a graph and searches it for you. It comes in two versions that share the same data and ideas:

| | Web version | Desktop version |
|---|---|---|
| **Where** | [`web`](web) | [`main.cpp`](main.cpp) |
| **Built with** | HTML, CSS and plain JavaScript | C++20 and SFML |
| **Runs on** | Any modern browser, phones included | Windows, or Linux with g++ |
| **Setup** | None | Visual Studio and SFML 2.5.1 |

---

## ✨ Features

| | Feature | What it does |
|---|---|---|
| 🧭 | **Plan a voyage** | Shows direct and connecting routes in one list. Sort by cheapest, fastest or fewest stops. |
| ⛵ | **Living sea chart** | A ship sails your route along real sea lanes, through Suez, Panama and Malacca. Drag, zoom, and tap ports or lanes for details. |
| 🪢 | **Build a route** | Choose every stop. It finds the cheapest ships that connect, flags broken legs and can suggest an order that works. |
| 🎫 | **Bookings** | Book for 1 to 100 passengers and get a ticket with a reference number. |
| ⚓ | **Harbour docks** | Ships wait in a first-come, first-served queue for a free berth, with estimated waiting times. |
| 🕸️ | **Network view** | See all 150 voyages at once, then filter by company, price or calm seas. |
| ⚙️ | **Preferences** | Pick companies, avoid ports or stormy waters, and set layover and voyage limits. Every search respects them. |
| 🎨 | **Watercolour scenes** | Ten painted backdrops with gulls, glinting water, lamps and sweeping lighthouse beams. |
| 🎵 | **Calm sound** | Slow harp music, sea swell and soft effects, generated live in the browser. Mute it or set each level. |

The web version also adapts to phones and respects the system's reduced motion setting.

---

## 📸 Screenshots

![Home](docs/screenshots/home.jpg)

| Plan a voyage | Build your own route |
|---|---|
| ![Plan a voyage](docs/screenshots/plan.jpg) | ![Build your own route](docs/screenshots/build.jpg) |
| **Bookings** | **Harbour docks** |
| ![Bookings](docs/screenshots/bookings.jpg) | ![Harbour docks](docs/screenshots/docks.jpg) |
| **The shipping network** | **Preferences** |
| ![The shipping network](docs/screenshots/network.jpg) | ![Preferences](docs/screenshots/preferences.jpg) |

**On a phone**

![Graph Navigator on a phone](docs/screenshots/phone.jpg)

---

## 🌐 Run the web version

There is nothing to install or build. Clone the repository and open `web/index.html` in a browser, or serve it locally:

```bash
git clone https://github.com/RoshailAhmad/Graph-Navigator.git
cd Graph-Navigator/web
python -m http.server 8000
```

Then open <http://localhost:8000>.

**Try this:** plan a voyage from **Jeddah** to **Port Louis**, then switch between *Cheapest* and *Fastest*. The cheapest route costs $28,866 and takes 24 days. The fastest costs $41,731 and takes 18.

<details>
<summary><b>Put it online with GitHub Pages</b></summary>
<br>

1. Open the repository's **Settings → Pages**.
2. Under **Build and deployment**, choose **Deploy from a branch**.
3. Pick the **main** branch and the **/ (root)** folder, then **Save**.
4. After a minute or two the app is live at `https://<owner>.github.io/Graph-Navigator/web/`.

</details>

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

<details>
<summary><b>Where the web and desktop versions differ</b></summary>
<br>

The web engine follows the same graph and search, but handles time more strictly, so some results differ from the desktop app:

- Every connection must leave after the previous ship arrives, using full dates. The desktop's fastest search compares only times of day, and its cheapest search does not check times.
- A ship that arrives at an earlier clock time than it left is treated as landing the next day in every search.
- Preferences apply to every search. In the desktop app they are collected but not yet passed to the graph.

</details>

---

## 🧱 Data structures

Written from scratch in both versions: as templates in [`DataStructures.h`](DataStructures.h), and as classes in [`web/engine.js`](web/engine.js).

| Structure | Used for | Desktop | Web |
|---|---|:---:|:---:|
| **Graph** | Ports as vertices, voyages as directed edges, stored as an adjacency list | ✅ | ✅ |
| **Linked list** | Each port's outgoing voyages | ✅ | ✅ |
| **Queue** | Ships waiting to dock | ✅ | ✅ |
| **Stack** | Last-in, first-out storage | ✅ | |
| **Min-heap** | Priority queue, smallest value first | ✅ | |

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

## 🖥️ Desktop version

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

**Using it:** the main menu offers direct routes, connecting routes, booking, shortest route, cheapest route, multi-leg route, docking queue and subgraph filters. Type port names without spaces, for example `HongKong` and `NewYork`.

---

## 📁 Project structure

```
Graph-Navigator/
├── web/                      # web version
│   ├── index.html            # page structure
│   ├── style.css             # look, layout and transitions
│   ├── engine.js             # graph, linked list, queue and route searches
│   ├── chart.js              # sea chart, ports, lanes and sailing ship
│   ├── scenes.js             # painted backdrops, gulls, light and lamps
│   ├── audio.js              # music and sound effects
│   ├── app.js                # screens and controls
│   ├── data.js               # voyages, port positions, sea lanes, coastlines
│   └── art/                  # background paintings
├── docs/                     # demo video and screenshots
├── main.cpp                  # desktop version: graph, searches, SFML windows
├── DataStructures.h          # linked list, queue, stack, min-heap
├── Routes.txt                # 150 voyages between 40 ports
├── arial.ttf                 # font used by the SFML windows
└── data-structures.vcxproj   # Visual Studio project
```

---

## 🙏 Credits

- Coastlines from [Natural Earth](https://www.naturalearthdata.com/)
- Fonts: [Almendra](https://fonts.google.com/specimen/Almendra) and [Alegreya Sans](https://fonts.google.com/specimen/Alegreya+Sans)
- The voyages are sample data. Nothing here books a real ship.

## 👤 Author

**Roshail Ahmad**, BS Software Engineering, FAST NUCES Islamabad
