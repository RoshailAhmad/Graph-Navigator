#include "DataStructures.h"
#include <SFML/Graphics.hpp>
#include <cmath>
#include <iostream>
#include <string>
#include <limits>
#include <fstream>
#include <functional>
#include <sstream>
ifstream file("Routes.txt");  
using namespace std;


struct PortPosition {
    string portName;
    float x;
    float y;
    PortPosition(string name = "", float px = 0, float py = 0)
        : portName(name), x(px), y(py) {}
};
// Function to register the user
struct User {
    string name;
    string id;
    User(string n, string i) : name(n), id(i) {}
};
// Preference structure
struct Preferences 
{
    int layoverTime = 0;
    LinkedList<string> preferredCompanies;
    LinkedList<string> bannedPorts;
    LinkedList<string> stormRegions;
    void setLayoverTime(int time) 
    {
        layoverTime = time;
        cout << "Your layover time preference is set!" << endl;
    }

    void addPreferredCompany(const string& company) 
    {
        preferredCompanies.push_back(company);
        cout << "Your preferred company is added!" << endl;
    }

    void addBannedPort(const string& port) {
        bannedPorts.push_back(port);
        cout << "Your banned port is added!" << endl;
    }

    void resetPreferences() {
        layoverTime = 0;
        preferredCompanies.clear();
        bannedPorts.clear();
        stormRegions.clear();
        cout << "Preferences reset." << endl;
    }
    void addStormRegion(const string& region) {
        stormRegions.push_back(region);
        cout << "Storm region added: " << region << endl;
    }
    void displayPreferences() {
        cout << "Preferred Companies: ";
        auto* pc = preferredCompanies.get_head();
        while (pc) {
            cout << pc->data << " ";
            pc = pc->next;
        }
        cout << "\nLayover Time: " << layoverTime << " minutes" << endl;
        cout << "Banned Ports: ";
        auto* bp = bannedPorts.get_head();
        while (bp) {
            cout << bp->data << " ";
            bp = bp->next;
        }
        cout << endl;
    }
};
// CSV parser: It refers to comma seprated values, it reads them and converts raw data into structured data
LinkedList<string> parseCSVToLinkedList(const string& s, char delimiter = ',') {
    LinkedList<string> list;
    string temp;
    for (char c : s) {
        if (c == delimiter) {
            if (!temp.empty()) {
                list.push_back(temp);
                temp.clear();
            }
        } else {
            // keep characters 
            temp.push_back(c);
        }
    }
    if (!temp.empty()) list.push_back(temp);
    return list;
}
// EDGE (One route between two ports)
struct Edge {
    string destination;
    string date;
    string departureTime;
    string arrivalTime;
    int cost;
    string company;

    Edge() : cost(0) {}

    Edge(const string& dst,
         const string& d,
         const string& depart,
         const string& arrive,
         int c,
         const string& comp): destination(dst),date(d),departureTime(depart),arrivalTime(arrive),cost(c),company(comp) {}
};
//ship struct
struct Ship {
    string name;
    string arrivalTime;
    string date;
    int duration;  

    Ship() : name(""), arrivalTime(""), date(""), duration(0) {}

    Ship(const string& n, const string& d, const string& t, int dur)
        : name(n), date(d), arrivalTime(t), duration(dur) {}
};
// PORT NODE (Vertex)
struct PortNode 
{
    string name;
    LinkedList<Edge> edges;
    // Docking/Layover queue
    queue<Ship> dockingQueue;  
    int dockingSlots = 2;  // Example: number of available docking slots
    int currentlyDocked = 0;
    PortNode(const string& n = "") : name(n) {}
};


// Returns true if date1 <= date2 (for connecting path logic)
bool isDateBeforeOrEqual(const std::string& date1, const std::string& date2) {
    int d1 = 0, m1 = 0, y1 = 0;
    int d2 = 0, m2 = 0, y2 = 0;
    char sep;

    // Parse date1
    std::istringstream iss1(date1);
    if (!(iss1 >> d1 >> sep >> m1 >> sep >> y1) || sep != '/') {
        return false; // Invalid format
    }

    // Parse date2
    std::istringstream iss2(date2);
    if (!(iss2 >> d2 >> sep >> m2 >> sep >> y2) || sep != '/') {
        return false; // Invalid format
    }

    if (y1 != y2) return y1 < y2;
    if (m1 != m2) return m1 < m2;
    return d1 <= d2;
}
// =======================================================
// MULTI-LEG ROUTE (LinkedList of Ports)
// =======================================================
class MultiLegRoute {
private:
    LinkedList<string> route;   // stores: Karachi → Dubai → Athens → ...

public:
    // Add port at end
    void addStop(const string& port) {
        route.push_back(port);
    }

    // Insert port before another port
    bool insertBefore(const string& target, const string& newPort) {
        auto* cur = route.get_head();
        while (cur) {
            if (cur->data == target) {
                route.insert_before(cur, newPort);
                return true;
            }
            cur = cur->next;
        }
        return false;
    }

    // Remove a port from the journey
    bool removeStop(const string& port) {
        auto* cur = route.get_head();
        while (cur) {
            if (cur->data == port) {
                route.remove(cur);
                return true;
            }
            cur = cur->next;
        }
        return false;
    }

    // Print journey as arrows
    void show() {
        auto* cur = route.get_head();
        while (cur) {
            cout << cur->data;
            if (cur->next) cout << " -> ";
            cur = cur->next;
        }
        cout << "\n";
    }

    // Return head pointer for traversal
    LinkedList<string>::Node* getHead() {
    return route.head; 
        return route.get_head();
    }

    bool empty() {
        return route.empty();
    }
};
float calculateDistance(float x1, float y1, float x2, float y2) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    return sqrt(dx * dx + dy * dy);
}
class RouteVisualization {
private:
    sf::RenderWindow window;
    sf::Font font;
    sf::VertexArray background;

    struct PortPosition {
        string name;
        sf::Vector2f position;
        sf::CircleShape circle;
        sf::Text label;
        bool isHighlighted;

        PortPosition() : isHighlighted(false) {}
    };

    LinkedList<PortPosition> portPositions;

    struct RouteEdge {
        string from;
        string to;
        sf::Color color;
        float thickness;
        Edge data;
        bool isHighlighted;
    };

    LinkedList<RouteEdge> routes;

    sf::Text hoverInfoBox;
    sf::RectangleShape hoverBackground;
    bool showHover;

    sf::Text titleText;
    sf::Text legendText;
    sf::RectangleShape backButton;
    sf::Text backButtonText;

    // Animation
    float pulseTime;

public:
    RouteVisualization()
        : window(sf::VideoMode(1400, 850), "Route Map Visualization"),
        background(sf::Quads, 4), showHover(false), pulseTime(0) {
        window.setFramerateLimit(60);

        if (!font.loadFromFile("arial.ttf")) {
            if (!font.loadFromFile("C:/Windows/Fonts/arial.ttf")) {
                font.loadFromFile("C:/Windows/Fonts/Arial.ttf");
            }
        }

        setupBackground();
        setupUI();
        setupPortPositions();
    }
    void addRouteWithValidation(const string& from, const string& to, const Edge& edgeData, bool isValid) {
        RouteEdge re;
        re.from = from;
        re.to = to;
        re.data = edgeData;
        re.isHighlighted = true;

        if (isValid) {
            re.color = sf::Color(50, 200, 50);    // Bright green for valid
            re.thickness = 5.0f;
        }
        else {
            re.color = sf::Color(220, 50, 50);    // Bright red for invalid
            re.thickness = 5.0f;
        }

        routes.push_back(re);
    }
    void updateLegendForCheapest() {
        legendText.setString(
            "Legend:\n"
            "  Red Line = Cheapest Route Path\n"
            "  Red Dots = Origin/Destination\n"
            "  Hover over segments for voyage details"
        );
    }
    void updateLegendForShortest() {
        legendText.setString(
            "Legend:\n"
            "  Red Line = Shortest Time Route Path\n"
            "  Red Dots = Origin/Destination\n"
            "  Hover over segments for voyage details\n"
            "  Optimized for minimum travel time"
        );
    }
    void setupBackground() {
        background[0].position = sf::Vector2f(0, 0);
        background[1].position = sf::Vector2f(1400, 0);
        background[2].position = sf::Vector2f(1400, 850);
        background[3].position = sf::Vector2f(0, 850);

        // Ocean blue gradient
        background[0].color = sf::Color(190, 220, 255);
        background[1].color = sf::Color(190, 220, 255);
        background[2].color = sf::Color(140, 180, 230);
        background[3].color = sf::Color(140, 180, 230);
    }

    void setupUI() {
        // Title
        titleText.setFont(font);
        titleText.setString("MARITIME ROUTE MAP - Direct Routes");
        titleText.setCharacterSize(28);
        titleText.setFillColor(sf::Color(20, 60, 120));
        titleText.setStyle(sf::Text::Bold);
        titleText.setPosition(30, 20);

        // Legend
        legendText.setFont(font);
        legendText.setString("Legend:\n  Red Line = Direct Route on Selected Date\n  Blue Line = Route on Other Dates\n  Red Dots = Origin/Destination\n  Hover over routes for details");
        legendText.setCharacterSize(13);
        legendText.setFillColor(sf::Color(30, 70, 130));
        legendText.setPosition(30, 65);

        // Back button
        backButton.setSize(sf::Vector2f(130, 45));
        backButton.setPosition(1240, 20);
        backButton.setFillColor(sf::Color(70, 130, 210));
        backButton.setOutlineColor(sf::Color(40, 90, 160));
        backButton.setOutlineThickness(2);

        backButtonText.setFont(font);
        backButtonText.setString("Back");
        backButtonText.setCharacterSize(20);
        backButtonText.setFillColor(sf::Color::White);
        backButtonText.setStyle(sf::Text::Bold);
        backButtonText.setPosition(1280, 30);

        // Hover info
        hoverInfoBox.setFont(font);
        hoverInfoBox.setCharacterSize(14);
        hoverInfoBox.setFillColor(sf::Color(10, 10, 10));

        hoverBackground.setFillColor(sf::Color(255, 255, 255, 250));
        hoverBackground.setOutlineColor(sf::Color(50, 100, 180));
        hoverBackground.setOutlineThickness(3);
    }

    void setupPortPositions() {
        struct PortCoord { string name; float x; float y; };
        PortCoord coords[] = {
            // East Asia
            {"HongKong", 1100, 480},
            {"Shanghai", 1130, 430},
            {"Tokyo", 1200, 450},
            {"Osaka", 1170, 470},
            {"Busan", 1150, 420},

            // Southeast Asia
            {"Singapore", 1050, 550},
            {"Jakarta", 1030, 590},
            {"Manila", 1110, 510},

            // South Asia
            {"Mumbai", 900, 510},
            {"Colombo", 930, 550},
            {"Karachi", 870, 490},
            {"Chittagong", 970, 510},

            // Middle East
            {"Dubai", 830, 490},
            {"AbuDhabi", 840, 500},
            {"Doha", 820, 485},
            {"Jeddah", 770, 495},

            // Australia
            {"Sydney", 1230, 680},
            {"Melbourne", 1200, 700},

            // East Africa
            {"Durban", 770, 660},
            {"CapeTown", 730, 690},
            {"PortLouis", 830, 630},

            // Mediterranean & Black Sea
            {"Istanbul", 700, 410},
            {"Alexandria", 720, 440},
            {"Athens", 690, 430},
            {"Genoa", 630, 390},
            {"Marseille", 610, 400},

            // Western Europe
            {"Lisbon", 530, 420},
            {"Hamburg", 630, 340},
            {"Rotterdam", 620, 350},
            {"Antwerp", 625, 355},
            {"London", 600, 360},
            {"Dublin", 580, 345},

            // Northern Europe
            {"Oslo", 640, 310},
            {"Stockholm", 660, 310},
            {"Helsinki", 680, 300},
            {"Copenhagen", 645, 330},

            // Americas
            {"NewYork", 300, 410},
            {"Montreal", 310, 380},
            {"Vancouver", 200, 370},
            {"LosAngeles", 170, 430},
        };

        int numPorts = sizeof(coords) / sizeof(coords[0]);

        for (int i = 0; i < numPorts; i++) {
            PortPosition pp;
            pp.name = coords[i].name;
            pp.position = sf::Vector2f(coords[i].x, coords[i].y);
            pp.isHighlighted = false;

            pp.circle.setRadius(6);
            pp.circle.setFillColor(sf::Color(50, 100, 180));
            pp.circle.setOutlineColor(sf::Color(30, 70, 140));
            pp.circle.setOutlineThickness(2);
            pp.circle.setPosition(pp.position.x - 6, pp.position.y - 6);

            pp.label.setFont(font);
            pp.label.setString(coords[i].name);
            pp.label.setCharacterSize(11);
            pp.label.setFillColor(sf::Color(10, 30, 70));
            pp.label.setStyle(sf::Text::Bold);
            pp.label.setPosition(pp.position.x + 10, pp.position.y - 8);

            portPositions.push_back(pp);
        }
    }

    sf::Vector2f getPortPosition(const string& portName) {
        auto* node = portPositions.get_head();
        while (node) {
            if (node->data.name == portName) {
                return node->data.position;
            }
            node = node->next;
        }
        return sf::Vector2f(700, 425);
    }

    void highlightPort(const string& portName) {
        auto* node = portPositions.get_head();
        while (node) {
            if (node->data.name == portName) {
                node->data.isHighlighted = true;
                node->data.circle.setRadius(9);
                node->data.circle.setFillColor(sf::Color(230, 60, 60));
                node->data.circle.setOutlineColor(sf::Color(200, 20, 20));
                node->data.circle.setOutlineThickness(3);
                node->data.circle.setPosition(node->data.position.x - 9, node->data.position.y - 9);
                node->data.label.setCharacterSize(13);
                node->data.label.setFillColor(sf::Color(200, 20, 20));
                node->data.label.setStyle(sf::Text::Bold);
            }
            node = node->next;
        }
    }

    void addRoute(const string& from, const string& to, const Edge& edgeData, bool isHighlighted) {
        RouteEdge re;
        re.from = from;
        re.to = to;
        re.data = edgeData;
        re.isHighlighted = isHighlighted;

        if (isHighlighted) {
            re.color = sf::Color(240, 40, 40); // Bright red
            re.thickness = 6.0f;
        }
        else {
            re.color = sf::Color(80, 120, 200, 180); // Semi-transparent blue
            re.thickness = 3.0f;
        }

        routes.push_back(re);
    }

    void clearRoutes() {
        routes.clear();
    }

    void setTitle(const string& newTitle) {
        titleText.setString(newTitle);
    }

    void drawRoute(const RouteEdge& route) {
        sf::Vector2f fromPos = getPortPosition(route.from);
        sf::Vector2f toPos = getPortPosition(route.to);

        // Calculate direction vector
        sf::Vector2f direction = toPos - fromPos;
        float length = sqrt(direction.x * direction.x + direction.y * direction.y);

        if (length < 1) return;

        direction.x /= length;
        direction.y /= length;

        // Perpendicular for thickness
        sf::Vector2f perpendicular(-direction.y, direction.x);

        // Apply pulse animation to highlighted routes
        float currentThickness = route.thickness;
        if (route.isHighlighted) {
            currentThickness += sin(pulseTime * 3.0f) * 1.5f;
        }

        // Draw thick line
        sf::VertexArray line(sf::TriangleStrip, 4);

        float halfThickness = currentThickness / 2.0f;

        line[0].position = fromPos + perpendicular * halfThickness;
        line[1].position = fromPos - perpendicular * halfThickness;
        line[2].position = toPos + perpendicular * halfThickness;
        line[3].position = toPos - perpendicular * halfThickness;

        for (int i = 0; i < 4; i++) {
            line[i].color = route.color;
        }

        window.draw(line);

        // Draw arrow head
        if (route.isHighlighted) {
            sf::CircleShape arrowHead(8, 3);
            arrowHead.setFillColor(route.color);
            arrowHead.setOrigin(8, 8);
            arrowHead.setPosition(toPos);

            float angle = atan2(direction.y, direction.x) * 180 / 3.14159f;
            arrowHead.setRotation(angle);

            window.draw(arrowHead);
        }
    }

    bool isPointNearLine(sf::Vector2f point, sf::Vector2f lineStart, sf::Vector2f lineEnd, float threshold) {
        sf::Vector2f line = lineEnd - lineStart;
        sf::Vector2f pointVec = point - lineStart;

        float lineLengthSq = line.x * line.x + line.y * line.y;
        if (lineLengthSq == 0) return false;

        float t = (pointVec.x * line.x + pointVec.y * line.y) / lineLengthSq;
        t = (t < 0) ? 0 : (t > 1) ? 1 : t;

        sf::Vector2f projection = lineStart + t * line;
        sf::Vector2f dist = point - projection;

        float distSq = dist.x * dist.x + dist.y * dist.y;
        return distSq <= threshold * threshold;
    }

    void checkHover(sf::Vector2f mousePos) {
        showHover = false;

        auto* routeNode = routes.get_head();
        while (routeNode) {
            RouteEdge& route = routeNode->data;
            sf::Vector2f fromPos = getPortPosition(route.from);
            sf::Vector2f toPos = getPortPosition(route.to);

            if (isPointNearLine(mousePos, fromPos, toPos, 20.0f)) {
                showHover = true;
                string hoverText = "=== VOYAGE DETAILS ===\n\n";
                hoverText += "Route: " + route.from + " -> " + route.to + "\n";
                hoverText += "Company: " + route.data.company + "\n";
                hoverText += "Date: " + route.data.date + "\n";
                hoverText += "Departure: " + route.data.departureTime + "\n";
                hoverText += "Arrival: " + route.data.arrivalTime + "\n";
                hoverText += "Cost: $" + to_string(route.data.cost);

                hoverInfoBox.setString(hoverText);

                // Position info box
                float infoX = mousePos.x + 20;
                float infoY = mousePos.y + 20;

                sf::FloatRect textBounds = hoverInfoBox.getLocalBounds();
                if (infoX + textBounds.width + 30 > 1400) infoX = mousePos.x - textBounds.width - 30;
                if (infoY + textBounds.height + 30 > 850) infoY = mousePos.y - textBounds.height - 30;

                hoverInfoBox.setPosition(infoX + 10, infoY + 10);
                hoverBackground.setSize(sf::Vector2f(textBounds.width + 30, textBounds.height + 30));
                hoverBackground.setPosition(infoX, infoY);

                break;
            }
            routeNode = routeNode->next;
        }
    }

    void run() {
        sf::Clock clock;

        while (window.isOpen()) {
            // Update animations
            pulseTime = clock.getElapsedTime().asSeconds();

            sf::Event event;
            while (window.pollEvent(event)) {
                if (event.type == sf::Event::Closed) {
                    window.close();
                    return;
                }

                if (event.type == sf::Event::MouseButtonPressed) {
                    sf::Vector2f mousePos(event.mouseButton.x, event.mouseButton.y);

                    if (backButton.getGlobalBounds().contains(mousePos)) {
                        window.close();
                        return;
                    }
                }

                if (event.type == sf::Event::MouseMoved) {
                    sf::Vector2f mousePos(event.mouseMove.x, event.mouseMove.y);

                    checkHover(mousePos);

                    if (backButton.getGlobalBounds().contains(mousePos)) {
                        backButton.setFillColor(sf::Color(90, 150, 230));
                    }
                    else {
                        backButton.setFillColor(sf::Color(70, 130, 210));
                    }
                }
            }

            // Draw
            window.clear();
            window.draw(background);

            // Draw non-highlighted routes first
            auto* routeNode = routes.get_head();
            while (routeNode) {
                if (!routeNode->data.isHighlighted) {
                    drawRoute(routeNode->data);
                }
                routeNode = routeNode->next;
            }

            // Draw highlighted routes on top
            routeNode = routes.get_head();
            while (routeNode) {
                if (routeNode->data.isHighlighted) {
                    drawRoute(routeNode->data);
                }
                routeNode = routeNode->next;
            }

            // Draw ports
            auto* portNode = portPositions.get_head();
            while (portNode) {
                window.draw(portNode->data.circle);
                window.draw(portNode->data.label);
                portNode = portNode->next;
            }

            // Draw UI
            window.draw(titleText);
            window.draw(legendText);
            window.draw(backButton);
            window.draw(backButtonText);

            // Draw hover info
            if (showHover) {
                window.draw(hoverBackground);
                window.draw(hoverInfoBox);
            }

            window.display();
        }
    }

    void addMultiLegRoute(LinkedList<Edge>& path, const string& origin, int routeNumber) {
        if (path.empty()) return;

        // Generate a unique color for this route based on route number
        sf::Color routeColor = getRouteColor(routeNumber);

        string currentPort = origin;
        auto* legNode = path.get_head();

        while (legNode) {
            Edge& leg = legNode->data;

            // Add this leg to the visualization
            RouteEdge re;
            re.from = currentPort;
            re.to = leg.destination;
            re.data = leg;
            re.isHighlighted = false;
            re.color = routeColor;
            re.thickness = 3.5f;

            routes.push_back(re);

            currentPort = leg.destination;
            legNode = legNode->next;
        }
    }

    sf::Color getRouteColor(int routeNumber) {
        // Generate different colors for different routes
        sf::Color colors[] = {
            sf::Color(220, 50, 50),    // Red
            sf::Color(50, 180, 50),    // Green
            sf::Color(50, 50, 220),    // Blue
            sf::Color(220, 150, 50),   // Orange
            sf::Color(180, 50, 180),   // Purple
            sf::Color(50, 180, 180),   // Cyan
            sf::Color(220, 220, 50),   // Yellow
            sf::Color(150, 100, 50),   // Brown
        };

        int colorIndex = routeNumber % 8;
        return colors[colorIndex];
    }

    void setTitleForConnecting(const string& origin, const string& destination, int routeCount) {
        string title = "Connecting Routes: " + origin + " -> " + destination;
        if (routeCount > 0) {
            title += " (" + to_string(routeCount) + " routes found)";
        }
        titleText.setString(title);
    }

    void updateLegendForConnecting() {
        legendText.setString(
            "Legend:\n"
            "  Different Colors = Different Route Options\n"
            "  Each color shows one complete route\n"
            "  Hover over any segment for details"
        );
    }
};
class SubgraphVisualization {
private:
    sf::RenderWindow window;
    sf::Font font;
    sf::VertexArray background;

    struct PortPosition {
        string name;
        sf::Vector2f position;
        sf::CircleShape circle;
        sf::Text label;
        bool isActive;

        PortPosition() : isActive(false) {}
    };

    LinkedList<PortPosition> portPositions;

    struct RouteEdge {
        string from;
        string to;
        sf::Color color;
        float thickness;
        Edge data;
        bool isActive;
    };

    LinkedList<RouteEdge> routes;

    sf::Text hoverInfoBox;
    sf::RectangleShape hoverBackground;
    bool showHover;

    sf::Text titleText;
    sf::Text legendText;
    sf::RectangleShape legendBox;
    sf::RectangleShape backButton;
    sf::Text backButtonText;

    float pulseTime;

    string filterType;
    string filterValue;

public:
    SubgraphVisualization(const string& type, const string& value)
        : window(sf::VideoMode(1400, 850), "Subgraph - Filtered Routes"),
        background(sf::Quads, 4), showHover(false), pulseTime(0),
        filterType(type), filterValue(value) {
        window.setFramerateLimit(60);

        if (!font.loadFromFile("arial.ttf")) {
            if (!font.loadFromFile("C:/Windows/Fonts/arial.ttf")) {
                font.loadFromFile("C:/Windows/Fonts/Arial.ttf");
            }
        }

        setupBackground();
        setupUI();
        setupPortPositions();
    }

    void setupBackground() {
        background[0].position = sf::Vector2f(0, 0);
        background[1].position = sf::Vector2f(1400, 0);
        background[2].position = sf::Vector2f(1400, 850);
        background[3].position = sf::Vector2f(0, 850);

        background[0].color = sf::Color(190, 220, 255);
        background[1].color = sf::Color(190, 220, 255);
        background[2].color = sf::Color(140, 180, 230);
        background[3].color = sf::Color(140, 180, 230);
    }

    void setupUI() {
        titleText.setFont(font);
        titleText.setString("SUBGRAPH: " + filterType + " = " + filterValue);
        titleText.setCharacterSize(28);
        titleText.setFillColor(sf::Color(20, 60, 120));
        titleText.setStyle(sf::Text::Bold);
        titleText.setPosition(30, 20);

        legendBox.setSize(sf::Vector2f(300, 180));
        legendBox.setPosition(30, 65);
        legendBox.setFillColor(sf::Color(255, 255, 255, 240));
        legendBox.setOutlineColor(sf::Color(50, 100, 180));
        legendBox.setOutlineThickness(3);

        legendText.setFont(font);
        updateLegend();
        legendText.setCharacterSize(13);
        legendText.setFillColor(sf::Color(30, 70, 130));
        legendText.setPosition(40, 75);

        backButton.setSize(sf::Vector2f(130, 45));
        backButton.setPosition(1240, 20);
        backButton.setFillColor(sf::Color(70, 130, 210));
        backButton.setOutlineColor(sf::Color(40, 90, 160));
        backButton.setOutlineThickness(2);

        backButtonText.setFont(font);
        backButtonText.setString("Back");
        backButtonText.setCharacterSize(20);
        backButtonText.setFillColor(sf::Color::White);
        backButtonText.setStyle(sf::Text::Bold);
        backButtonText.setPosition(1280, 30);

        hoverInfoBox.setFont(font);
        hoverInfoBox.setCharacterSize(14);
        hoverInfoBox.setFillColor(sf::Color(10, 10, 10));

        hoverBackground.setFillColor(sf::Color(255, 255, 255, 250));
        hoverBackground.setOutlineColor(sf::Color(50, 100, 180));
        hoverBackground.setOutlineThickness(3);
    }

    void updateLegend() {
        string legend = "Legend:\n";
        legend += "  Bright Green = Active Routes\n";
        legend += "  Faded Gray = Inactive Ports\n";
        legend += "  Bright Dots = Active Ports\n";
        legend += "\nFilter Applied:\n";
        legend += "  " + filterType + ": " + filterValue + "\n";
        legend += "\nHover over routes for details";
        legendText.setString(legend);
    }

    void setupPortPositions() {
        struct PortCoord { string name; float x; float y; };
        PortCoord coords[] = {
            {"HongKong", 1100, 480}, {"Shanghai", 1130, 430}, {"Tokyo", 1200, 450},
            {"Osaka", 1170, 470}, {"Busan", 1150, 420}, {"Singapore", 1050, 550},
            {"Jakarta", 1030, 590}, {"Manila", 1110, 510}, {"Mumbai", 900, 510},
            {"Colombo", 930, 550}, {"Karachi", 870, 490}, {"Chittagong", 970, 510},
            {"Dubai", 830, 490}, {"AbuDhabi", 840, 500}, {"Doha", 820, 485},
            {"Jeddah", 770, 495}, {"Sydney", 1230, 680}, {"Melbourne", 1200, 700},
            {"Durban", 770, 660}, {"CapeTown", 730, 690}, {"PortLouis", 830, 630},
            {"Istanbul", 700, 410}, {"Alexandria", 720, 440}, {"Athens", 690, 430},
            {"Genoa", 630, 390}, {"Marseille", 610, 400}, {"Lisbon", 530, 420},
            {"Hamburg", 630, 340}, {"Rotterdam", 620, 350}, {"Antwerp", 625, 355},
            {"London", 600, 360}, {"Dublin", 580, 345}, {"Oslo", 640, 310},
            {"Stockholm", 660, 310}, {"Helsinki", 680, 300}, {"Copenhagen", 645, 330},
            {"NewYork", 300, 410}, {"Montreal", 310, 380}, {"Vancouver", 200, 370},
            {"LosAngeles", 170, 430}
        };

        int numPorts = sizeof(coords) / sizeof(coords[0]);

        for (int i = 0; i < numPorts; i++) {
            PortPosition pp;
            pp.name = coords[i].name;
            pp.position = sf::Vector2f(coords[i].x, coords[i].y);
            pp.isActive = false;

            pp.circle.setRadius(6);
            pp.circle.setFillColor(sf::Color(120, 120, 120, 150));
            pp.circle.setOutlineColor(sf::Color(80, 80, 80, 150));
            pp.circle.setOutlineThickness(2);
            pp.circle.setPosition(pp.position.x - 6, pp.position.y - 6);

            pp.label.setFont(font);
            pp.label.setString(coords[i].name);
            pp.label.setCharacterSize(11);
            pp.label.setFillColor(sf::Color(80, 80, 80, 180));
            pp.label.setStyle(sf::Text::Bold);
            pp.label.setPosition(pp.position.x + 10, pp.position.y - 8);

            portPositions.push_back(pp);
        }
    }

    sf::Vector2f getPortPosition(const string& portName) {
        auto* node = portPositions.get_head();
        while (node) {
            if (node->data.name == portName) {
                return node->data.position;
            }
            node = node->next;
        }
        return sf::Vector2f(700, 425);
    }

    void activatePort(const string& portName) {
        auto* node = portPositions.get_head();
        while (node) {
            if (node->data.name == portName) {
                node->data.isActive = true;
                node->data.circle.setRadius(8);
                node->data.circle.setFillColor(sf::Color(50, 200, 50));
                node->data.circle.setOutlineColor(sf::Color(30, 150, 30));
                node->data.circle.setOutlineThickness(3);
                node->data.circle.setPosition(node->data.position.x - 8, node->data.position.y - 8);
                node->data.label.setCharacterSize(12);
                node->data.label.setFillColor(sf::Color(20, 100, 20));
                node->data.label.setStyle(sf::Text::Bold);
            }
            node = node->next;
        }
    }

    void addRoute(const string& from, const string& to, const Edge& edgeData, bool isActive) {
        RouteEdge re;
        re.from = from;
        re.to = to;
        re.data = edgeData;
        re.isActive = isActive;

        if (isActive) {
            re.color = sf::Color(50, 220, 50);
            re.thickness = 6.0f;
            activatePort(from);
            activatePort(to);
        }
        else {
            re.color = sf::Color(150, 150, 150, 100);
            re.thickness = 2.0f;
        }

        routes.push_back(re);
    }

    void drawRoute(const RouteEdge& route) {
        sf::Vector2f fromPos = getPortPosition(route.from);
        sf::Vector2f toPos = getPortPosition(route.to);

        sf::Vector2f direction = toPos - fromPos;
        float length = sqrt(direction.x * direction.x + direction.y * direction.y);

        if (length < 1) return;

        direction.x /= length;
        direction.y /= length;

        sf::Vector2f perpendicular(-direction.y, direction.x);

        float currentThickness = route.thickness;
        if (route.isActive) {
            currentThickness += sin(pulseTime * 3.0f) * 1.5f;
        }

        sf::VertexArray line(sf::TriangleStrip, 4);

        float halfThickness = currentThickness / 2.0f;

        line[0].position = fromPos + perpendicular * halfThickness;
        line[1].position = fromPos - perpendicular * halfThickness;
        line[2].position = toPos + perpendicular * halfThickness;
        line[3].position = toPos - perpendicular * halfThickness;

        for (int i = 0; i < 4; i++) {
            line[i].color = route.color;
        }

        window.draw(line);

        if (route.isActive) {
            sf::CircleShape arrowHead(8, 3);
            arrowHead.setFillColor(route.color);
            arrowHead.setOrigin(8, 8);
            arrowHead.setPosition(toPos);

            float angle = atan2(direction.y, direction.x) * 180 / 3.14159f;
            arrowHead.setRotation(angle);

            window.draw(arrowHead);
        }
    }

    bool isPointNearLine(sf::Vector2f point, sf::Vector2f lineStart, sf::Vector2f lineEnd, float threshold) {
        sf::Vector2f line = lineEnd - lineStart;
        sf::Vector2f pointVec = point - lineStart;

        float lineLengthSq = line.x * line.x + line.y * line.y;
        if (lineLengthSq == 0) return false;

        float t = (pointVec.x * line.x + pointVec.y * line.y) / lineLengthSq;
        t = (t < 0) ? 0 : (t > 1) ? 1 : t;

        sf::Vector2f projection = lineStart + t * line;
        sf::Vector2f dist = point - projection;

        float distSq = dist.x * dist.x + dist.y * dist.y;
        return distSq <= threshold * threshold;
    }

    void checkHover(sf::Vector2f mousePos) {
        showHover = false;

        auto* routeNode = routes.get_head();
        while (routeNode) {
            RouteEdge& route = routeNode->data;
            if (!route.isActive) {
                routeNode = routeNode->next;
                continue;
            }

            sf::Vector2f fromPos = getPortPosition(route.from);
            sf::Vector2f toPos = getPortPosition(route.to);

            if (isPointNearLine(mousePos, fromPos, toPos, 20.0f)) {
                showHover = true;
                string hoverText = "=== ACTIVE ROUTE ===\n\n";
                hoverText += "Route: " + route.from + " -> " + route.to + "\n";
                hoverText += "Company: " + route.data.company + "\n";
                hoverText += "Date: " + route.data.date + "\n";
                hoverText += "Departure: " + route.data.departureTime + "\n";
                hoverText += "Arrival: " + route.data.arrivalTime + "\n";
                hoverText += "Cost: $" + to_string(route.data.cost);

                hoverInfoBox.setString(hoverText);

                float infoX = mousePos.x + 20;
                float infoY = mousePos.y + 20;

                sf::FloatRect textBounds = hoverInfoBox.getLocalBounds();
                if (infoX + textBounds.width + 30 > 1400) infoX = mousePos.x - textBounds.width - 30;
                if (infoY + textBounds.height + 30 > 850) infoY = mousePos.y - textBounds.height - 30;

                hoverInfoBox.setPosition(infoX + 10, infoY + 10);
                hoverBackground.setSize(sf::Vector2f(textBounds.width + 30, textBounds.height + 30));
                hoverBackground.setPosition(infoX, infoY);

                break;
            }
            routeNode = routeNode->next;
        }
    }

    void run() {
        sf::Clock clock;

        while (window.isOpen()) {
            pulseTime = clock.getElapsedTime().asSeconds();

            sf::Event event;
            while (window.pollEvent(event)) {
                if (event.type == sf::Event::Closed) {
                    window.close();
                    return;
                }

                if (event.type == sf::Event::MouseButtonPressed) {
                    sf::Vector2f mousePos(event.mouseButton.x, event.mouseButton.y);

                    if (backButton.getGlobalBounds().contains(mousePos)) {
                        window.close();
                        return;
                    }
                }

                if (event.type == sf::Event::MouseMoved) {
                    sf::Vector2f mousePos(event.mouseMove.x, event.mouseMove.y);

                    checkHover(mousePos);

                    if (backButton.getGlobalBounds().contains(mousePos)) {
                        backButton.setFillColor(sf::Color(90, 150, 230));
                    }
                    else {
                        backButton.setFillColor(sf::Color(70, 130, 210));
                    }
                }
            }

            window.clear();
            window.draw(background);

            auto* routeNode = routes.get_head();
            while (routeNode) {
                if (!routeNode->data.isActive) {
                    drawRoute(routeNode->data);
                }
                routeNode = routeNode->next;
            }

            routeNode = routes.get_head();
            while (routeNode) {
                if (routeNode->data.isActive) {
                    drawRoute(routeNode->data);
                }
                routeNode = routeNode->next;
            }

            auto* portNode = portPositions.get_head();
            while (portNode) {
                window.draw(portNode->data.circle);
                window.draw(portNode->data.label);
                portNode = portNode->next;
            }

            window.draw(legendBox);
            window.draw(titleText);
            window.draw(legendText);
            window.draw(backButton);
            window.draw(backButtonText);

            if (showHover) {
                window.draw(hoverBackground);
                window.draw(hoverInfoBox);
            }

            window.display();
        }
    }
};
class SFMLBookingConfirmation{
private:
    sf::RenderWindow window;
    sf::Font font;
    sf::VertexArray background;

    sf::Text titleText;
    sf::Text detailsText;
    sf::RectangleShape contentBox;
    sf::RectangleShape okButton;
    sf::Text okButtonText;
    sf::RectangleShape viewMapButton;
    sf::Text viewMapButtonText;

    Edge routeEdge;
    string origin;
    string destination;
    string passengerName;
    int numPassengers;
    int totalCost;
    string bookingRef;

    bool showMap;

public:
    SFMLBookingConfirmation(const string& orig, const string& dest, const Edge& edge,
        const string& passenger, int numPass, int cost, const string& ref)
        : window(sf::VideoMode(700, 650), "Booking Confirmation"),
        background(sf::Quads, 4),
        origin(orig), destination(dest), routeEdge(edge),
        passengerName(passenger), numPassengers(numPass),
        totalCost(cost), bookingRef(ref), showMap(false) {

        window.setFramerateLimit(60);

        if (!font.loadFromFile("arial.ttf")) {
            if (!font.loadFromFile("C:/Windows/Fonts/arial.ttf")) {
                font.loadFromFile("C:/Windows/Fonts/Arial.ttf");
            }
        }

        setupUI();
    }

    void setupUI() {
        // Background gradient
        background[0].position = sf::Vector2f(0, 0);
        background[1].position = sf::Vector2f(700, 0);
        background[2].position = sf::Vector2f(700, 650);
        background[3].position = sf::Vector2f(0, 650);

        background[0].color = sf::Color(200, 220, 255);
        background[1].color = sf::Color(200, 220, 255);
        background[2].color = sf::Color(150, 180, 230);
        background[3].color = sf::Color(150, 180, 230);

        // Content box - MADE TALLER
        contentBox.setSize(sf::Vector2f(640, 520));
        contentBox.setPosition(30, 30);
        contentBox.setFillColor(sf::Color(255, 255, 255, 245));
        contentBox.setOutlineColor(sf::Color(70, 130, 210));
        contentBox.setOutlineThickness(3);

        // Title with checkmark
        titleText.setFont(font);
        titleText.setString("BOOKING CONFIRMED");
        titleText.setCharacterSize(30);
        titleText.setFillColor(sf::Color(20, 150, 50));
        titleText.setStyle(sf::Text::Bold);

        sf::FloatRect titleBounds = titleText.getLocalBounds();
        titleText.setOrigin(titleBounds.width / 2, 0);
        titleText.setPosition(350, 50);

        // Details text - FIXED FORMATTING
        detailsText.setFont(font);
        string details = "";
        details += "Booking Reference:  " + bookingRef + "\n";
        details += "___________________________________________\n\n";

        details += "PASSENGER INFORMATION\n";
        details += "Name:  " + passengerName + "\n";
        details += "Number of Passengers:  " + to_string(numPassengers) + "\n";
        details += "___________________________________________\n\n";

        details += "VOYAGE DETAILS\n";
        details += "Route:  " + origin + " -> " + destination + "\n";
        details += "Company:  " + routeEdge.company + "\n";
        details += "Date:  " + routeEdge.date + "\n";
        details += "Departure:  " + routeEdge.departureTime + "\n";
        details += "Arrival:  " + routeEdge.arrivalTime + "\n";
        details += "___________________________________________\n\n";

        details += "COST BREAKDOWN\n";
        details += "Cost per person:  $" + to_string(routeEdge.cost) + "\n";
        details += "Total passengers:  " + to_string(numPassengers) + "\n\n";
        details += "TOTAL COST:  $" + to_string(totalCost);

        detailsText.setString(details);
        detailsText.setCharacterSize(15);
        detailsText.setFillColor(sf::Color(30, 30, 30));
        detailsText.setLineSpacing(1.4f);
        detailsText.setPosition(60, 100);

        // View Map button - MOVED DOWN
        viewMapButton.setSize(sf::Vector2f(280, 50));
        viewMapButton.setPosition(80, 570);
        viewMapButton.setFillColor(sf::Color(70, 130, 210));
        viewMapButton.setOutlineColor(sf::Color(40, 90, 160));
        viewMapButton.setOutlineThickness(2);

        viewMapButtonText.setFont(font);
        viewMapButtonText.setString("View Route on Map");
        viewMapButtonText.setCharacterSize(18);
        viewMapButtonText.setFillColor(sf::Color::White);
        viewMapButtonText.setStyle(sf::Text::Bold);

        sf::FloatRect mapBounds = viewMapButtonText.getLocalBounds();
        viewMapButtonText.setOrigin(mapBounds.width / 2, mapBounds.height / 2);
        viewMapButtonText.setPosition(220, 595);

        // OK button - MOVED DOWN
        okButton.setSize(sf::Vector2f(280, 50));
        okButton.setPosition(380, 570);
        okButton.setFillColor(sf::Color(20, 150, 50));
        okButton.setOutlineColor(sf::Color(10, 100, 30));
        okButton.setOutlineThickness(2);

        okButtonText.setFont(font);
        okButtonText.setString("Done");
        okButtonText.setCharacterSize(18);
        okButtonText.setFillColor(sf::Color::White);
        okButtonText.setStyle(sf::Text::Bold);

        sf::FloatRect okBounds = okButtonText.getLocalBounds();
        okButtonText.setOrigin(okBounds.width / 2, okBounds.height / 2);
        okButtonText.setPosition(520, 595);
    }

    void showMapVisualization() {
        RouteVisualization mapViz;
        mapViz.setTitle("Booked Route: " + origin + " → " + destination);

        // Update legend
        string legendStr = "Legend:\n";
        legendStr += "  Red Line = Your Booked Route\n";
        legendStr += "  Red Dots = Origin/Destination\n";
        legendStr += "  Booking Ref: " + bookingRef;

        // Add the booked route
        mapViz.addRoute(origin, destination, routeEdge, true);

        // Highlight ports
        mapViz.highlightPort(origin);
        mapViz.highlightPort(destination);

        // Show map
        mapViz.run();
    }

    void run() {
        while (window.isOpen()) {
            sf::Event event;
            while (window.pollEvent(event)) {
                if (event.type == sf::Event::Closed) {
                    window.close();
                    return;
                }

                if (event.type == sf::Event::MouseButtonPressed) {
                    sf::Vector2f mousePos(event.mouseButton.x, event.mouseButton.y);

                    if (okButton.getGlobalBounds().contains(mousePos)) {
                        window.close();
                        return;
                    }

                    if (viewMapButton.getGlobalBounds().contains(mousePos)) {
                        showMapVisualization();
                    }
                }

                if (event.type == sf::Event::MouseMoved) {
                    sf::Vector2f mousePos(event.mouseMove.x, event.mouseMove.y);

                    if (okButton.getGlobalBounds().contains(mousePos)) {
                        okButton.setFillColor(sf::Color(30, 180, 70));
                    }
                    else {
                        okButton.setFillColor(sf::Color(20, 150, 50));
                    }

                    if (viewMapButton.getGlobalBounds().contains(mousePos)) {
                        viewMapButton.setFillColor(sf::Color(90, 150, 230));
                    }
                    else {
                        viewMapButton.setFillColor(sf::Color(70, 130, 210));
                    }
                }

                if (event.type == sf::Event::KeyPressed) {
                    if (event.key.code == sf::Keyboard::Return ||
                        event.key.code == sf::Keyboard::Escape) {
                        window.close();
                        return;
                    }
                }
            }

            // Draw
            window.clear();
            window.draw(background);
            window.draw(contentBox);
            window.draw(titleText);
            window.draw(detailsText);
            window.draw(viewMapButton);
            window.draw(viewMapButtonText);
            window.draw(okButton);
            window.draw(okButtonText);
            window.display();
        }
    }
};
class SFMLMessageBox {
private:
    sf::RenderWindow window;
    sf::Font font;
    sf::VertexArray background;
    sf::Text titleText;
    sf::Text messageText;
    sf::RectangleShape okButton;
    sf::Text okButtonText;
    sf::RectangleShape contentBox;

    string title;
    string message;

public:
    SFMLMessageBox(const string& t, const string& msg)
        : window(sf::VideoMode(600, 400), "Notification"),
        background(sf::Quads, 4),
        title(t), message(msg) {
        window.setFramerateLimit(60);

        if (!font.loadFromFile("arial.ttf")) {
            if (!font.loadFromFile("C:/Windows/Fonts/arial.ttf")) {
                font.loadFromFile("C:/Windows/Fonts/Arial.ttf");
            }
        }

        setupUI();
    }

    void setupUI() {
        // Background gradient
        background[0].position = sf::Vector2f(0, 0);
        background[1].position = sf::Vector2f(600, 0);
        background[2].position = sf::Vector2f(600, 400);
        background[3].position = sf::Vector2f(0, 400);

        background[0].color = sf::Color(200, 220, 255);
        background[1].color = sf::Color(200, 220, 255);
        background[2].color = sf::Color(150, 180, 230);
        background[3].color = sf::Color(150, 180, 230);

        // Content box
        contentBox.setSize(sf::Vector2f(540, 280));
        contentBox.setPosition(30, 30);
        contentBox.setFillColor(sf::Color(255, 255, 255, 240));
        contentBox.setOutlineColor(sf::Color(70, 130, 210));
        contentBox.setOutlineThickness(3);

        // Title
        titleText.setFont(font);
        titleText.setString(title);
        titleText.setCharacterSize(24);
        titleText.setFillColor(sf::Color(20, 80, 160));
        titleText.setStyle(sf::Text::Bold);

        sf::FloatRect titleBounds = titleText.getLocalBounds();
        titleText.setOrigin(titleBounds.width / 2, 0);
        titleText.setPosition(300, 50);

        // Message
        messageText.setFont(font);
        messageText.setString(message);
        messageText.setCharacterSize(16);
        messageText.setFillColor(sf::Color(30, 30, 30));
        messageText.setLineSpacing(1.5f);

        sf::FloatRect msgBounds = messageText.getLocalBounds();
        messageText.setOrigin(msgBounds.width / 2, msgBounds.height / 2);
        messageText.setPosition(300, 180);

        // OK button
        okButton.setSize(sf::Vector2f(150, 45));
        okButton.setPosition(225, 320);
        okButton.setFillColor(sf::Color(70, 130, 210));
        okButton.setOutlineColor(sf::Color(40, 90, 160));
        okButton.setOutlineThickness(2);

        okButtonText.setFont(font);
        okButtonText.setString("OK");
        okButtonText.setCharacterSize(20);
        okButtonText.setFillColor(sf::Color::White);
        okButtonText.setStyle(sf::Text::Bold);

        sf::FloatRect okBounds = okButtonText.getLocalBounds();
        okButtonText.setOrigin(okBounds.width / 2, okBounds.height / 2);
        okButtonText.setPosition(300, 342);
    }

    void show() {
        while (window.isOpen()) {
            sf::Event event;
            while (window.pollEvent(event)) {
                if (event.type == sf::Event::Closed) {
                    window.close();
                    return;
                }

                if (event.type == sf::Event::MouseButtonPressed) {
                    sf::Vector2f mousePos(event.mouseButton.x, event.mouseButton.y);

                    if (okButton.getGlobalBounds().contains(mousePos)) {
                        window.close();
                        return;
                    }
                }

                if (event.type == sf::Event::MouseMoved) {
                    sf::Vector2f mousePos(event.mouseMove.x, event.mouseMove.y);

                    if (okButton.getGlobalBounds().contains(mousePos)) {
                        okButton.setFillColor(sf::Color(90, 150, 230));
                    }
                    else {
                        okButton.setFillColor(sf::Color(70, 130, 210));
                    }
                }

                // Press Enter to close
                if (event.type == sf::Event::KeyPressed) {
                    if (event.key.code == sf::Keyboard::Return ||
                        event.key.code == sf::Keyboard::Escape) {
                        window.close();
                        return;
                    }
                }
            }

            // Draw
            window.clear();
            window.draw(background);
            window.draw(contentBox);
            window.draw(titleText);
            window.draw(messageText);
            window.draw(okButton);
            window.draw(okButtonText);
            window.display();
        }
    }
};
// ============================================
// SFML DOCKING QUEUE MANAGEMENT WINDOW
// ============================================
class SFMLDockingQueueWindow {
private:
    sf::RenderWindow window;
    sf::Font font;
    sf::VertexArray background;

    sf::Text titleText;
    sf::Text statusText;
    sf::RectangleShape contentBox;

    sf::RectangleShape dockedBox;
    sf::Text dockedTitle;
    sf::Text dockedList;

    sf::RectangleShape waitingBox;
    sf::Text waitingTitle;
    sf::Text waitingList;

    sf::RectangleShape summaryBox;
    sf::Text summaryText;

    sf::RectangleShape closeButton;
    sf::Text closeButtonText;

    string portName;
    int totalSlots;
    int dockedCount;
    int waitingCount;
    string dockedShips;
    string waitingShips;

public:
    SFMLDockingQueueWindow(const string& port, int slots, int docked, int waiting,
        const string& dockedList, const string& waitList)
        : window(sf::VideoMode(900, 700), "Docking Queue Status"),
        background(sf::Quads, 4),
        portName(port), totalSlots(slots), dockedCount(docked),
        waitingCount(waiting), dockedShips(dockedList), waitingShips(waitList) {

        window.setFramerateLimit(60);

        if (!font.loadFromFile("arial.ttf")) {
            if (!font.loadFromFile("C:/Windows/Fonts/arial.ttf")) {
                font.loadFromFile("C:/Windows/Fonts/Arial.ttf");
            }
        }

        setupUI();
    }

    void setupUI() {
        // Background gradient
        background[0].position = sf::Vector2f(0, 0);
        background[1].position = sf::Vector2f(900, 0);
        background[2].position = sf::Vector2f(900, 700);
        background[3].position = sf::Vector2f(0, 700);

        background[0].color = sf::Color(200, 220, 255);
        background[1].color = sf::Color(200, 220, 255);
        background[2].color = sf::Color(150, 180, 230);
        background[3].color = sf::Color(150, 180, 230);

        // Title
        titleText.setFont(font);
        titleText.setString("DOCKING QUEUE STATUS");
        titleText.setCharacterSize(32);
        titleText.setFillColor(sf::Color(20, 80, 160));
        titleText.setStyle(sf::Text::Bold);

        sf::FloatRect titleBounds = titleText.getLocalBounds();
        titleText.setOrigin(titleBounds.width / 2, 0);
        titleText.setPosition(450, 30);

        // Status info
        statusText.setFont(font);
        string status = "Port: " + portName + "\n";
        status += "Available Slots: " + to_string(totalSlots) + "\n";
        status += "Total Ships in Queue: " + to_string(dockedCount + waitingCount);
        statusText.setString(status);
        statusText.setCharacterSize(18);
        statusText.setFillColor(sf::Color(30, 30, 30));
        statusText.setStyle(sf::Text::Bold);
        statusText.setPosition(50, 90);

        // Docked ships box
        dockedBox.setSize(sf::Vector2f(820, 230));
        dockedBox.setPosition(40, 170);
        dockedBox.setFillColor(sf::Color(220, 255, 220, 240));
        dockedBox.setOutlineColor(sf::Color(50, 180, 50));
        dockedBox.setOutlineThickness(3);

        dockedTitle.setFont(font);
        dockedTitle.setString("SHIPS CURRENTLY DOCKING");
        dockedTitle.setCharacterSize(20);
        dockedTitle.setFillColor(sf::Color(20, 100, 20));
        dockedTitle.setStyle(sf::Text::Bold);
        dockedTitle.setPosition(60, 185);

        dockedList.setFont(font);
        dockedList.setString(dockedShips.empty() ? "No ships currently docked" : dockedShips);
        dockedList.setCharacterSize(15);
        dockedList.setFillColor(sf::Color(30, 30, 30));
        dockedList.setLineSpacing(1.4f);
        dockedList.setPosition(60, 220);

        // Waiting ships box
        waitingBox.setSize(sf::Vector2f(820, 200));
        waitingBox.setPosition(40, 420);
        waitingBox.setFillColor(sf::Color(255, 240, 220, 240));
        waitingBox.setOutlineColor(sf::Color(220, 150, 50));
        waitingBox.setOutlineThickness(3);

        waitingTitle.setFont(font);
        waitingTitle.setString("SHIPS WAITING IN QUEUE");
        waitingTitle.setCharacterSize(20);
        waitingTitle.setFillColor(sf::Color(150, 80, 20));
        waitingTitle.setStyle(sf::Text::Bold);
        waitingTitle.setPosition(60, 435);

        waitingList.setFont(font);
        waitingList.setString(waitingShips.empty() ? "No ships waiting" : waitingShips);
        waitingList.setCharacterSize(15);
        waitingList.setFillColor(sf::Color(30, 30, 30));
        waitingList.setLineSpacing(1.4f);
        waitingList.setPosition(60, 470);

        // Summary box
        summaryBox.setSize(sf::Vector2f(300, 50));
        summaryBox.setPosition(50, 635);
        summaryBox.setFillColor(sf::Color(70, 130, 210, 230));
        summaryBox.setOutlineColor(sf::Color(40, 90, 160));
        summaryBox.setOutlineThickness(2);

        summaryText.setFont(font);
        summaryText.setString("Summary: " + to_string(dockedCount) + " docked, " +
            to_string(waitingCount) + " waiting");
        summaryText.setCharacterSize(16);
        summaryText.setFillColor(sf::Color::White);
        summaryText.setStyle(sf::Text::Bold);
        summaryText.setPosition(70, 650);

        // Close button
        closeButton.setSize(sf::Vector2f(200, 50));
        closeButton.setPosition(650, 635);
        closeButton.setFillColor(sf::Color(70, 130, 210));
        closeButton.setOutlineColor(sf::Color(40, 90, 160));
        closeButton.setOutlineThickness(2);

        closeButtonText.setFont(font);
        closeButtonText.setString("Close");
        closeButtonText.setCharacterSize(20);
        closeButtonText.setFillColor(sf::Color::White);
        closeButtonText.setStyle(sf::Text::Bold);

        sf::FloatRect closeBounds = closeButtonText.getLocalBounds();
        closeButtonText.setOrigin(closeBounds.width / 2, closeBounds.height / 2);
        closeButtonText.setPosition(750, 660);
    }

    void show() {
        while (window.isOpen()) {
            sf::Event event;
            while (window.pollEvent(event)) {
                if (event.type == sf::Event::Closed) {
                    window.close();
                    return;
                }

                if (event.type == sf::Event::MouseButtonPressed) {
                    sf::Vector2f mousePos(event.mouseButton.x, event.mouseButton.y);

                    if (closeButton.getGlobalBounds().contains(mousePos)) {
                        window.close();
                        return;
                    }
                }

                if (event.type == sf::Event::MouseMoved) {
                    sf::Vector2f mousePos(event.mouseMove.x, event.mouseMove.y);

                    if (closeButton.getGlobalBounds().contains(mousePos)) {
                        closeButton.setFillColor(sf::Color(90, 150, 230));
                    }
                    else {
                        closeButton.setFillColor(sf::Color(70, 130, 210));
                    }
                }

                if (event.type == sf::Event::KeyPressed) {
                    if (event.key.code == sf::Keyboard::Escape ||
                        event.key.code == sf::Keyboard::Return) {
                        window.close();
                        return;
                    }
                }
            }

            // Draw
            window.clear();
            window.draw(background);
            window.draw(titleText);
            window.draw(statusText);

            window.draw(dockedBox);
            window.draw(dockedTitle);
            window.draw(dockedList);

            window.draw(waitingBox);
            window.draw(waitingTitle);
            window.draw(waitingList);

            window.draw(summaryBox);
            window.draw(summaryText);

            window.draw(closeButton);
            window.draw(closeButtonText);

            window.display();
        }
    }
};
// ============================================
// SFML LOADING MESSAGE WINDOW
// ============================================
class SFMLLoadingWindow {
private:
    sf::RenderWindow window;
    sf::Font font;
    sf::VertexArray background;

    sf::Text titleText;
    sf::Text messageText;
    sf::CircleShape loadingCircle;
    sf::RectangleShape progressBar;
    sf::RectangleShape progressFill;

    float progress;
    float rotation;
    bool isSuccess;
    string message;

public:
    SFMLLoadingWindow(const string& msg, bool success = false)
        : window(sf::VideoMode(600, 350), success ? "Success" : "Loading"),
        background(sf::Quads, 4),
        progress(0), rotation(0), isSuccess(success), message(msg) {

        window.setFramerateLimit(60);

        if (!font.loadFromFile("arial.ttf")) {
            if (!font.loadFromFile("C:/Windows/Fonts/arial.ttf")) {
                font.loadFromFile("C:/Windows/Fonts/Arial.ttf");
            }
        }

        setupUI();
    }

    void setupUI() {
        // Background gradient
        background[0].position = sf::Vector2f(0, 0);
        background[1].position = sf::Vector2f(600, 0);
        background[2].position = sf::Vector2f(600, 350);
        background[3].position = sf::Vector2f(0, 350);

        background[0].color = sf::Color(200, 220, 255);
        background[1].color = sf::Color(200, 220, 255);
        background[2].color = sf::Color(150, 180, 230);
        background[3].color = sf::Color(150, 180, 230);

        // Title
        titleText.setFont(font);
        titleText.setString(isSuccess ? "SUCCESS!" : "LOADING...");
        titleText.setCharacterSize(36);
        titleText.setFillColor(isSuccess ? sf::Color(20, 150, 50) : sf::Color(20, 80, 160));
        titleText.setStyle(sf::Text::Bold);

        sf::FloatRect titleBounds = titleText.getLocalBounds();
        titleText.setOrigin(titleBounds.width / 2, 0);
        titleText.setPosition(300, 50);

        // Message
        messageText.setFont(font);
        messageText.setString(message);
        messageText.setCharacterSize(18);
        messageText.setFillColor(sf::Color(30, 30, 30));
        messageText.setLineSpacing(1.5f);

        sf::FloatRect msgBounds = messageText.getLocalBounds();
        messageText.setOrigin(msgBounds.width / 2, msgBounds.height / 2);
        messageText.setPosition(300, 180);

        // Loading circle
        loadingCircle.setRadius(40);
        loadingCircle.setPointCount(30);
        loadingCircle.setFillColor(sf::Color::Transparent);
        loadingCircle.setOutlineColor(sf::Color(70, 130, 210));
        loadingCircle.setOutlineThickness(5);
        loadingCircle.setOrigin(40, 40);
        loadingCircle.setPosition(300, 260);

        // Progress bar
        progressBar.setSize(sf::Vector2f(400, 30));
        progressBar.setPosition(100, 240);
        progressBar.setFillColor(sf::Color(220, 220, 220));
        progressBar.setOutlineColor(sf::Color(70, 130, 210));
        progressBar.setOutlineThickness(2);

        progressFill.setSize(sf::Vector2f(0, 26));
        progressFill.setPosition(102, 242);
        progressFill.setFillColor(isSuccess ? sf::Color(50, 200, 50) : sf::Color(70, 130, 210));
    }

    void show(float duration = 2.0f) {
        sf::Clock clock;

        while (window.isOpen() && clock.getElapsedTime().asSeconds() < duration) {
            sf::Event event;
            while (window.pollEvent(event)) {
                if (event.type == sf::Event::Closed) {
                    window.close();
                    return;
                }
            }

            // Update animations
            if (!isSuccess) {
                rotation += 5.0f;
                loadingCircle.setRotation(rotation);
            }

            float elapsed = clock.getElapsedTime().asSeconds();
            progress = (elapsed / duration) * 396.0f; // 396 = 400 - 4 (padding)
            progressFill.setSize(sf::Vector2f(progress, 26));

            // Draw
            window.clear();
            window.draw(background);
            window.draw(titleText);
            window.draw(messageText);

            if (isSuccess) {
                window.draw(progressBar);
                window.draw(progressFill);
            }
            else {
                window.draw(loadingCircle);
            }

            window.display();
        }

        window.close();
    }
};
// =======================================================
// GRAPH (Adjacency List Using ONLY LinkedList)
// =======================================================
class Graph {
private:
    LinkedList<PortNode> ports;   // All ports

    // ---------------------------------------------------
    // Find existing Port
    // ---------------------------------------------------
    PortNode* findPort(const string& name) {
        auto* cur = ports.get_head();
        while (cur) {
            if (cur->data.name == name)
                return &cur->data;
            cur = cur->next;
        }
        return nullptr;
    }

struct UserPreferences 
{
public:
    bool enabled = false;  // if false: ignore filtering

    // Company filtering
    bool allowSpecificCompanies = false;
    LinkedList<string> preferredCompanies;

    // Ports to avoid
    LinkedList<string> bannedPorts;

    // Max voyage time in minutes
    bool limitTime = false;
    int maxVoyageMinutes = 0;
    LinkedList<string> stormAffectedRegions;  // NEW
    bool avoidStorms = false;
    void clear() {
        enabled = false;
        allowSpecificCompanies = false;
        while (!preferredCompanies.empty()) preferredCompanies.pop_back();
        while (!bannedPorts.empty()) bannedPorts.pop_back();

        // ADD THESE:
        while (!stormAffectedRegions.empty()) stormAffectedRegions.pop_back();
        avoidStorms = false;

        limitTime = false;
        maxVoyageMinutes = 0;
    }
}prefs;

    // ---------------------------------------------------
    // Return index of port in the list (for visited[])
    // ---------------------------------------------------
    int getPortIndex(const string& name) {
        int idx = 0;
        auto* cur = ports.get_head();
        while (cur) {
            if (cur->data.name == name)
                return idx;
            cur = cur->next;
            idx++;
        }
        return -1;
    }
    // ---------------------------------------------------
    // Multi-leg DFS: find ALL connecting routes
    // ---------------------------------------------------
   void dfsMultiLeg(const string& current, const string& destination, int earliestTime,
                     bool* visited, LinkedList<Edge>& path, int& costSoFar, bool& foundAny,
                     const string& origin)

    {
        PortNode* p = findPort(current);
        if (!p) return;

        visited[getPortIndex(current)] = true;

        auto* eNode = p->edges.get_head();
        while (eNode) {
            Edge e = eNode->data;
// --- PREFERENCE FILTERING CHECK ---
if (prefs.enabled) {

if (prefs.allowSpecificCompanies) {
    bool foundCompany = false;
    auto* pc = prefs.preferredCompanies.get_head();
    while (pc) {
        if (e.company == pc->data) { foundCompany = true; break; }
        pc = pc->next;
    }
    if (!foundCompany) {
        eNode = eNode->next;
        continue;
    }
}

auto* bpnode = prefs.bannedPorts.get_head();
bool banned = false;
while (bpnode) {
    if (e.destination == bpnode->data) { banned = true; break; }
    bpnode = bpnode->next;
}
if (banned) { eNode = eNode->next; continue; }


    // 3. Max voyage time
    if (prefs.limitTime) {
        int travelTime = getTimeInMinutes(e.departureTime, e.arrivalTime);
        if (travelTime > prefs.maxVoyageMinutes) {
            eNode = eNode->next;
            continue;
        }
    }
}

if (!path.empty()) {
    Edge& prevLeg = path.tail->data;
    // Only reject if this edge's date is BEFORE previous leg's date
    if (!isDateBeforeOrEqual(prevLeg.date, e.date)) {
        eNode = eNode->next;
        continue;   
    }
}
            path.push_back(e);
            costSoFar += e.cost;

            if (e.destination == destination) {
                cout << "\nFOUND MULTI-LEG ROUTE\n";
                cout << "---------------------------------\n";

                string fromPort = origin;
                auto* leg = path.get_head();
                while (leg) {
                    cout << leg->data.company << " | "
                         << fromPort << " -> " << leg->data.destination
                         << " | Depart " << leg->data.departureTime
                         << " | Arrive " << leg->data.arrivalTime
                         << " | Cost " << leg->data.cost << "\n";
                    fromPort = leg->data.destination;
                    leg = leg->next;
                }

                cout << "TOTAL COST = " << costSoFar << "\n";
                cout << "---------------------------------\n";

                foundAny = true;

                path.pop_back();
                costSoFar -= e.cost;
                eNode = eNode->next;
                continue;
            }

            int idx = getPortIndex(e.destination);
            if (idx != -1 && !visited[idx]) {
                int arrivalTime = convertToMinutes(e.date, e.arrivalTime);
                dfsMultiLeg(e.destination, destination, arrivalTime, visited, path, costSoFar, foundAny, origin);
             }

            path.pop_back();
            costSoFar -= e.cost;

            eNode = eNode->next;
        }

        visited[getPortIndex(current)] = false;
    }
public:
        Graph() {}
        size_t getPortCount() const {
            return ports.size();
        }
    int getTimeInMinutes(const std::string& departure, const std::string& arrival) {
        int dh = 0, dm = 0, ah = 0, am = 0;
        char sep;

        // Parse departure HH:MM
        std::istringstream dss(departure);
        if (!(dss >> dh >> sep >> dm) || sep != ':') {
            return -1; // invalid departure time format
        }

        // Parse arrival HH:MM
        std::istringstream ass(arrival);
        if (!(ass >> ah >> sep >> am) || sep != ':') {
            return -1; // invalid arrival time format
        }

        int depMins = dh * 60 + dm;
        int arrMins = ah * 60 + am;

        if (arrMins < depMins)
            arrMins += 24 * 60; // handle overnight case

        return arrMins - depMins;
    }
// convert date dd/mm/yyyy and time HH:MM into a roughly comparable minute value
int convertToMinutes(const std::string& date, const std::string& time) {
    int d = 0, m = 0, y = 0, h = 0, min = 0;
    char sep;

    // Parse date: dd/mm/yyyy
    std::istringstream ds(date);
    if (!(ds >> d >> sep >> m >> sep >> y) || sep != '/') {
        return -1;  // invalid date format
    }

    // Parse time: HH:MM
    std::istringstream ts(time);
    if (!(ts >> h >> sep >> min) || sep != ':') {
        return -1; // invalid time format
    }

    // Same conversion logic you used
    return ((y * 12 * 31) + (m * 31) + d) * 24 * 60 + (h * 60 + min);
}
void collectAllConnectingRoutes(const string& current, const string& destination,
    int earliestTime, bool* visited, LinkedList<Edge>& path,
    int& costSoFar, int& routeCount, const string& origin,
    RouteVisualization& mapViz)
{
    PortNode* p = findPort(current);
    if (!p) return;

    visited[getPortIndex(current)] = true;

    auto* eNode = p->edges.get_head();
    while (eNode) {
        Edge e = eNode->data;

        // Preference filtering (if enabled)
        if (prefs.enabled) {
            if (prefs.allowSpecificCompanies) {
                bool foundCompany = false;
                auto* pc = prefs.preferredCompanies.get_head();
                while (pc) {
                    if (e.company == pc->data) { foundCompany = true; break; }
                    pc = pc->next;
                }
                if (!foundCompany) {
                    eNode = eNode->next;
                    continue;
                }
            }

            auto* bpnode = prefs.bannedPorts.get_head();
            bool banned = false;
            while (bpnode) {
                if (e.destination == bpnode->data) { banned = true; break; }
                bpnode = bpnode->next;
            }
            if (banned) { eNode = eNode->next; continue; }

            if (prefs.limitTime) {
                int travelTime = getTimeInMinutes(e.departureTime, e.arrivalTime);
                if (travelTime > prefs.maxVoyageMinutes) {
                    eNode = eNode->next;
                    continue;
                }
            }
        }

        int legDeparture = convertToMinutes(e.date, e.departureTime);
        if (legDeparture < earliestTime) {
            eNode = eNode->next;
            continue;
        }

        path.push_back(e);
        costSoFar += e.cost;

        if (e.destination == destination) {
            routeCount++;

            // Print to console
            cout << "\n========== ROUTE " << routeCount << " ==========\n";
            string fromPort = origin;
            auto* leg = path.get_head();
            while (leg) {
                cout << leg->data.company << " | "
                    << fromPort << " -> " << leg->data.destination
                    << " | Date: " << leg->data.date
                    << " | Depart " << leg->data.departureTime
                    << " | Arrive " << leg->data.arrivalTime
                    << " | Cost $" << leg->data.cost << "\n";
                fromPort = leg->data.destination;
                leg = leg->next;
            }
            cout << "TOTAL COST: $" << costSoFar << "\n";
            cout << "==============================\n";

            // ⭐ ADD TO VISUALIZATION - Create a copy of path
            LinkedList<Edge> pathCopy = path;
            mapViz.addMultiLegRoute(pathCopy, origin, routeCount);

            path.pop_back();
            costSoFar -= e.cost;
            eNode = eNode->next;
            continue;
        }

        int idx = getPortIndex(e.destination);
        if (idx != -1 && !visited[idx]) {
            int arrivalTime = convertToMinutes(e.date, e.arrivalTime);
            collectAllConnectingRoutes(e.destination, destination, arrivalTime, visited,
                path, costSoFar, routeCount, origin, mapViz);
        }

        path.pop_back();
        costSoFar -= e.cost;

        eNode = eNode->next;
    }

    visited[getPortIndex(current)] = false;
}
void displayRoute(const string& origin, const string& destination, const string& date, const UserPreferences& prefs) {
    // Search for the route (simulate finding a route)
    cout << "Route found from " << origin << " to " << destination << " on " << date << endl;
    // Check if the route aligns with preferences
    bool alignsWithPreference = true;  // Replace with real condition
    if (alignsWithPreference) {
        cout << "This route aligns with your preference" << endl;
    } else {
        cout << "This route does not align with your preference" << endl;
    }
}

bool validateMultiLegRoute(const LinkedList<string>& stops, const UserPreferences& prefs) {
    bool valid = true;
    return valid;
}
void showDirectRoutesWithVisualization(const string& origin, const string& destination, const string& date) {
    // Create visualization window
    RouteVisualization mapViz;

    // Find port
    PortNode* port = findPort(origin);
    if (!port) {
        cout << "Origin port not found: " << origin << "\n";
        cout << "Press Enter to continue...";
        cin.get();
        return;
    }

    bool routeFound = false;
    int routeCount = 0;

    // Search for ALL direct routes (not just exact date match)
    auto* edgeNode = port->edges.get_head();
    while (edgeNode) {
        Edge& route = edgeNode->data;

        // Check if destination matches
        if (route.destination == destination) {
            routeCount++;

            // Check if date matches
            if (route.date == date) {
                routeFound = true;

                // Add as highlighted route (red line)
                mapViz.addRoute(origin, destination, route, true);

                // Print to console
                cout << "\n========== DIRECT ROUTE FOUND ==========\n";
                cout << "Route:     " << origin << " -> " << destination << "\n";
                cout << "Company:   " << route.company << "\n";
                cout << "Date:      " << route.date << "\n";
                cout << "Departure: " << route.departureTime << "\n";
                cout << "Arrival:   " << route.arrivalTime << "\n";
                cout << "Cost:      $" << route.cost << "\n";
                cout << "========================================\n\n";
            }
            else {
                // Show other available dates as blue routes
                mapViz.addRoute(origin, destination, route, false);
            }
        }
        edgeNode = edgeNode->next;
    }

    if (routeCount == 0) {
        cout << "No routes exist between " << origin << " and " << destination << "\n";
        cout << "Press Enter to continue...";
        cin.get();
        return;
    }

    if (!routeFound) {
        cout << "No direct route found for date: " << date << "\n";
        cout << "However, " << routeCount << " route(s) exist on other dates.\n";
        cout << "(Shown in blue on the map)\n\n";
    }

    // Highlight origin and destination ports
    mapViz.highlightPort(origin);
    mapViz.highlightPort(destination);

    // Update title with specific route info
    mapViz.setTitle("Direct Routes: " + origin + " -> " + destination);

    // Show the visualization window
    mapViz.run();
}

LinkedList<string> splitToList(const string& s, char delim = ',') {
    LinkedList<string> list;
    string temp = "";
    for (char c : s) {
        if (c == delim) {
            if (!temp.empty()) list.push_back(temp);
            temp = "";
        } else {
            temp += c;
        }
    }
    if (!temp.empty()) list.push_back(temp);
    return list;
}

void clearPreferences() {
    prefs.clear();
}
// Finds an edge from 'from' to 'to' whose date is >= minDate.
// If found, copies that Edge into outEdge and returns true.
// If multiple edges qualify, picks the earliest date (stable).
bool findEdgeOnOrAfter(const string& from, const string& to, const string& minDate, Edge &outEdge) {
    PortNode* p = findPort(from);
    if (!p) return false;

    Edge best;
    bool found = false;

    auto* eNode = p->edges.get_head();
    while (eNode) {
        Edge e = eNode->data;
        // --- PREFERENCE FILTERING CHECK ---
if (prefs.enabled) {

if (prefs.allowSpecificCompanies) {
    bool foundCompany = false;
    auto* pc = prefs.preferredCompanies.get_head();
    while (pc) {
        if (e.company == pc->data) { foundCompany = true; break; }
        pc = pc->next;
    }
    if (!foundCompany) {
        eNode = eNode->next;
        continue;
    }
}
auto* bpnode = prefs.bannedPorts.get_head();
bool banned = false;
while (bpnode) {
    if (e.destination == bpnode->data) { banned = true; break; }
    bpnode = bpnode->next;
}
if (banned) { eNode = eNode->next; continue; }
    // 3. Max voyage time
    if (prefs.limitTime) {
        int travelTime = getTimeInMinutes(e.departureTime, e.arrivalTime);
        if (travelTime > prefs.maxVoyageMinutes) {
            eNode = eNode->next;
            continue;
        }
    }
}
        if (e.destination == to) {
            // check e.date >= minDate (i.e., minDate <= e.date)
            if (isDateBeforeOrEqual(minDate, e.date)) {
                if (!found) {
                    best = e;
                    found = true;
                } else {
                    // pick earlier date among qualifying edges
                    if (isDateBeforeOrEqual(e.date, best.date)) {
                        best = e;
                    }
                }
            }
        }
        eNode = eNode->next;
    }

    if (found) {
        outEdge = best;
    }
    return found;
}

int indexOf(const string& name) {
    for (int i = 0; i < ports.size(); i++) {
        PortNode* p = ports.getByIndex(i);
        if (p->name == name)
            return i;
    }
    return -1;
}

void generateMultiLegRoute(const string& origin, const string& destination, const string& startDate) {
    cout << "\n=== MULTI-LEG ROUTE BUILDER ===\n";
    cout << "Origin: " << origin << "\n";
    cout << "Destination: " << destination << "\n";
    cout << "Start Date: " << startDate << "\n\n";

    cout << "Enter number of intermediate stops: ";
    int n;
    cin >> n;
    cin.ignore();

    // Collect stops from user
    LinkedList<string> stopsList;
    for (int i = 0; i < n; ++i) {
        string port;
        cout << "Enter stop " << (i + 1) << ": ";
        getline(cin, port);

        // Trim spaces
        while (!port.empty() && isspace((unsigned char)port.front()))
            port.erase(0, 1);
        while (!port.empty() && isspace((unsigned char)port.back()))
            port.pop_back();

        if (!port.empty()) stopsList.push_back(port);
    }

    // Build full route: origin -> stops -> destination
    LinkedList<string> fullRoute;
    fullRoute.push_back(origin);
    {
        auto* s = stopsList.get_head();
        while (s) {
            fullRoute.push_back(s->data);
            s = s->next;
        }
    }
    fullRoute.push_back(destination);

    cout << "\n--- YOUR ROUTE ---\n";
    auto* displayNode = fullRoute.get_head();
    while (displayNode) {
        cout << displayNode->data;
        if (displayNode->next) cout << " -> ";
        displayNode = displayNode->next;
    }
    cout << "\n\n";

    // ⭐ CREATE VISUALIZATION
    RouteVisualization mapViz;
    mapViz.setTitle("Your Custom Multi-Leg Route");

    // Update legend for custom route
    string legendText = "Legend:\n";
    legendText += "  Green Line = Valid leg (route exists)\n";
    legendText += "  Red Line = Invalid leg (no route found)\n";
    legendText += "  Red Dots = Ports in your route\n";
    legendText += "  Hover over lines for details";
    // Validate each leg and add to visualization
    string currentMinDate = startDate;
    bool allValid = true;
    LinkedList<Edge> chosenLegs;
    int legNumber = 0;

    auto* a = fullRoute.get_head();
    while (a != nullptr && a->next != nullptr) {
        legNumber++;
        string from = a->data;
        string to = a->next->data;

        cout << "Checking leg " << legNumber << ": " << from << " -> " << to << "... ";

        // Find port node for 'from'
        PortNode* p = findPort(from);
        if (!p) {
            cout << "❌ INVALID (Port " << from << " not found)\n";
            allValid = false;

            // Add as invalid leg (red line)
            Edge invalidEdge(to, currentMinDate, "N/A", "N/A", 0, "No Route");
            mapViz.addRouteWithValidation(from, to, invalidEdge, false);

            a = a->next;
            continue;
        }

        // Find best route for this leg
        auto* eNode = p->edges.get_head();
        bool found = false;
        Edge best;
        int bestCost = 2147483647; // INT_MAX equivalent

        while (eNode) {
            Edge& cand = eNode->data;
            if (cand.destination == to) {
                // Check date >= currentMinDate
                if (isDateBeforeOrEqual(currentMinDate, cand.date)) {
                    // Apply preferences if enabled
                    bool skipEdge = false;

                    if (prefs.enabled) {
                        // Company filtering
                        if (prefs.allowSpecificCompanies) {
                            bool foundCompany = false;
                            auto* pc = prefs.preferredCompanies.get_head();
                            while (pc) {
                                if (cand.company == pc->data) {
                                    foundCompany = true;
                                    break;
                                }
                                pc = pc->next;
                            }
                            if (!foundCompany) skipEdge = true;
                        }

                        // Banned ports
                        auto* bpnode = prefs.bannedPorts.get_head();
                        while (bpnode) {
                            if (cand.destination == bpnode->data) {
                                skipEdge = true;
                                break;
                            }
                            bpnode = bpnode->next;
                        }

                        // Time limit
                        if (prefs.limitTime && !skipEdge) {
                            int travelTime = getTimeInMinutes(cand.departureTime, cand.arrivalTime);
                            if (travelTime > prefs.maxVoyageMinutes) {
                                skipEdge = true;
                            }
                        }
                    }

                    if (!skipEdge && cand.cost < bestCost) {
                        bestCost = cand.cost;
                        best = cand;
                        found = true;
                    }
                }
            }
            eNode = eNode->next;
        }

        if (!found) {
            cout << "INVALID (No route found on/after " << currentMinDate << ")\n";
            allValid = false;

            // Add as invalid leg (red line)
            Edge invalidEdge(to, currentMinDate, "N/A", "N/A", 0, "No Route");
            mapViz.addRoute(from, to, invalidEdge, false);
        }
        else {
            cout << "VALID (" << best.company << ", $" << best.cost << ")\n";

            // Add as valid leg (green line will be set differently)
            chosenLegs.push_back(best);

            // Add to visualization as highlighted (we'll use custom color)
            mapViz.addRouteWithValidation(from, to, best, true);  // GREEN

            currentMinDate = best.date;
        }

        a = a->next;
    }

    // Print summary
    cout << "\n-------- ROUTE SUMMARY --------\n";
    if (!chosenLegs.empty()) {
        string fromPort = origin;
        int totalCost = 0;
        auto* legNode = chosenLegs.get_head();

        while (legNode) {
            Edge& e = legNode->data;
            cout << fromPort << " -> " << e.destination
                << " | Date: " << e.date
                << " | Depart: " << e.departureTime
                << " | Arrive: " << e.arrivalTime
                << " | Company: " << e.company
                << " | Cost: $" << e.cost << "\n";
            totalCost += e.cost;
            fromPort = e.destination;
            legNode = legNode->next;
        }
        cout << "\nTOTAL COST: $" << totalCost << "\n";
    }
    else {
        cout << "No valid legs found.\n";
    }
    cout << "--------------------------------\n";

    if (allValid) {
        cout << "\n SUCCESS! All legs are valid.\n";
        mapViz.setTitle("Your Custom Route - ALL VALID ✓");
    }
    else {
        cout << "\nWARNING: Some legs are invalid.\n";
        mapViz.setTitle("Your Custom Route - CHECK INVALID LEGS");
    }

    // Highlight all ports in the route
    auto* portNode = fullRoute.get_head();
    while (portNode) {
        mapViz.highlightPort(portNode->data);
        portNode = portNode->next;
    }

    cout << "\n=== Opening map visualization... ===\n";
    cout << "Green lines = Valid routes\n";
    cout << "Red/Blue lines = Check these legs\n\n";

    // Show the map
    mapViz.run();
}

void arriveAtPort(const string& portName, const string& shipName, const string& arrivalTime, int durationMinutes) {
    PortNode* p = getOrCreatePort(portName);
    Ship s(shipName, "01/01/1970", arrivalTime, durationMinutes); // date if needed; adjust accordingly
    p->dockingQueue.push(s);
    cout << "Ship " << shipName << " added to docking queue at " << portName << "\n";
}


void processDockingQueue(const string& portName, int slots) {
    PortNode* p = findPort(portName);
    if (!p) {
        cout << "No such port: " << portName << "\n";

        SFMLMessageBox errorBox("Port Not Found",
            "Port '" + portName + "' does not exist.\nPlease check the port name and try again.");
        errorBox.show();
        return;
    }

    queue<Ship>& q = p->dockingQueue;

    // Print to console (for logging)
    cout << "\n=== DOCKING QUEUE STATUS ===\n";
    cout << "Port: " << portName << "\n";
    cout << "Available slots: " << slots << "\n";
    cout << "Ships in queue: " << q.size() << "\n\n";

    int dockedCount = 0;
    int waitingCount = 0;
    string dockedShipsStr = "";
    string waitingShipsStr = "";

    // Create a temporary queue to process
    queue<Ship> tempQ = q;

    // Process ships that can dock
    for (int i = 0; i < slots && !q.empty(); ++i) {
        Ship s = q.front();
        q.pop();

        dockedShipsStr += "Ship '" + s.name + "' - DOCKING NOW\n";
        dockedShipsStr += "  Arrival: " + s.arrivalTime + "\n";
        dockedShipsStr += "  Handling Time: " + to_string(s.duration) + " hours\n\n";

        cout << "✓ Ship '" << s.name << "' is NOW DOCKING at " << portName
            << ". Handling time: " << s.duration << " hours.\n";
        dockedCount++;
    }
    // Show remaining ships that must wait
    if (!q.empty()) {
        cout << "\n--- Ships WAITING in Queue ---\n";
        queue<Ship> displayQ = q;
        int position = 1;

        while (!displayQ.empty()) {
            Ship s = displayQ.front();
            displayQ.pop();

            waitingShipsStr += "Position " + to_string(position) + ": Ship '" + s.name + "'\n";
            waitingShipsStr += "  Estimated wait time: " + to_string(position * 4) + " hours\n\n";

            cout << "Ship '" << s.name << "' is WAITING (position "
                << position << " in queue)\n";

            waitingCount++;
            position++;
        }
    }

    cout << "\nSummary: " << dockedCount << " docked, "
        << waitingCount << " waiting\n";
    cout << "============================\n";
    SFMLDockingQueueWindow dockingWindow(portName, slots, dockedCount, waitingCount,
        dockedShipsStr, waitingShipsStr);
    dockingWindow.show();
}

    PortNode* getOrCreatePort(const string& name) {
        PortNode* p = findPort(name);
        if (p) return p;

        ports.push_back(PortNode(name));
        return &ports.tail->data;
    }

    void bookRoute(const string& origin, const string& destination, const string& date) {
        cout << "\n=== ROUTE BOOKING SYSTEM ===\n";

        // Validation 1: Check if ports exist
        if (!findPort(origin)) {
            cout << "ERROR: Origin port '" << origin << "' does not exist.\n";

            SFMLMessageBox errorBox("Booking Failed",
                "Origin port '" + origin + "' does not exist.\nPlease check the port name and try again.");
            errorBox.show();
            return;
        }
        if (!findPort(destination)) {
            cout << "ERROR: Destination port '" << destination << "' does not exist.\n";

            SFMLMessageBox errorBox("Booking Failed",
                "Destination port '" + destination + "' does not exist.\nPlease check the port name and try again.");
            errorBox.show();
            return;
        }

        // Validation 2: Check if route exists
        PortNode* port = findPort(origin);
        bool routeExists = false;
        Edge selectedRoute;

        auto* edgeNode = port->edges.get_head();
        while (edgeNode) {
            if (edgeNode->data.destination == destination && edgeNode->data.date == date) {
                routeExists = true;
                selectedRoute = edgeNode->data;
                break;
            }
            edgeNode = edgeNode->next;
        }

        if (!routeExists) {
            cout << "ERROR: No direct route exists from " << origin << " to "
                << destination << " on " << date << "\n";

            SFMLMessageBox errorBox("Booking Failed",
                "No direct route exists from " + origin + " to " + destination +
                "\non " + date + ".\n\nTry searching for connecting routes instead.");
            errorBox.show();
            return;
        }

        // Validation 3: Get passenger details
        string passengerName;
        int numPassengers;

        cout << "\nEnter passenger name: ";
        getline(cin, passengerName);

        if (passengerName.empty()) {
            cout << "ERROR: Passenger name cannot be empty.\n";

            SFMLMessageBox errorBox("Booking Failed",
                "Passenger name cannot be empty.\nPlease try again.");
            errorBox.show();
            return;
        }

        cout << "Enter number of passengers: ";
        cin >> numPassengers;
        cin.ignore();

        if (numPassengers <= 0 || numPassengers > 100) {
            cout << "ERROR: Invalid number of passengers (1-100 allowed).\n";

            SFMLMessageBox errorBox("Booking Failed",
                "Invalid number of passengers.\nPlease enter between 1 and 100 passengers.");
            errorBox.show();
            return;
        }

        // Calculate total cost
        int totalCost = selectedRoute.cost * numPassengers;

        // Generate booking reference
        string bookingRef = "BK" + to_string(rand() % 9000 + 1000);

        // Print to console
        cout << "\n--- BOOKING CONFIRMATION ---\n";
        cout << "Route: " << origin << " -> " << destination << "\n";
        cout << "Date: " << selectedRoute.date << "\n";
        cout << "Departure: " << selectedRoute.departureTime << "\n";
        cout << "Arrival: " << selectedRoute.arrivalTime << "\n";
        cout << "Company: " << selectedRoute.company << "\n";
        cout << "Passenger: " << passengerName << "\n";
        cout << "Number of passengers: " << numPassengers << "\n";
        cout << "Cost per person: $" << selectedRoute.cost << "\n";
        cout << "TOTAL COST: $" << totalCost << "\n";
        cout << "----------------------------\n";
        cout << "✓ BOOKING SUCCESSFUL!\n";
        cout << "Booking reference: " << bookingRef << "\n";

        // SHOW SFML BOOKING CONFIRMATION WINDOW
        SFMLBookingConfirmation bookingWindow(origin, destination, selectedRoute,
            passengerName, numPassengers,
            totalCost, bookingRef);
        bookingWindow.run();
    }

    void addRoute(string origin, string dest, string date,
                  string depart, string arrive, int cost, string company)
    {
        PortNode* p = getOrCreatePort(origin);
        p->edges.push_back(Edge(dest, date, depart, arrive, cost, company));
    }

    void showDirectRoutes(const string& origin, const string& destination, const string& date) {
        PortNode* port = findPort(origin);
        if (!port) {
            cout << "Origin port not found.\n";
            return;
        }

        bool routeFound = false;
        auto* edgeNode = port->edges.get_head();
        while (edgeNode) {
            Edge& route = edgeNode->data;

            if (route.destination == destination && route.date == date) {
                routeFound = true;
                cout << "\nDIRECT ROUTE FOUND\n";
                cout << origin << " → " << destination << "\n";
                cout << "Company:   " << route.company << "\n";
                cout << "Cost:      " << route.cost << "\n";
                cout << "Depart:    " << route.departureTime << "\n";
                cout << "Arrive:    " << route.arrivalTime << "\n";

                // Check preferences
                bool matchesPreference = true;

                // Check preferred companies
                if (!prefs.preferredCompanies.empty()) {
                    matchesPreference = false;
                    auto* pc = prefs.preferredCompanies.get_head();
                    while (pc) {
                        if (route.company == pc->data) {
                            matchesPreference = true;
                            break;
                        }
                        pc = pc->next;
                    }
                }

                // Check banned ports
                if (matchesPreference) {
                    auto* bp = prefs.bannedPorts.get_head();
                    while (bp) {
                        if (route.destination == bp->data) {
                            matchesPreference = false;
                            break;
                        }
                        bp = bp->next;
                    }
                }

                // Check storm regions
                if (matchesPreference) {
                    auto* sr = prefs.stormAffectedRegions.get_head();
                    while (sr) {
                        if (route.destination == sr->data || origin == sr->data) {
                            matchesPreference = false;
                            break;
                        }
                        sr = sr->next;
                    }
                }

                // Display result
                if (matchesPreference) {
                    cout << "\n✓ This route aligns with your preferences\n";
                }
                else {
                    cout << "\n✗ This route does not align with your preferences\n";
                }
            }
            edgeNode = edgeNode->next;
        }

        if (!routeFound) {
            cout << "No direct routes found.\n";
        }
    }


void showAllConnectingRoutes(const string& origin, const string& destination, const string& date)
{
    cout << "\n=== SEARCHING CONNECTING ROUTES ===\n";
    cout << "Origin: " << origin << "\n";
    cout << "Destination: " << destination << "\n";
    cout << "Date: " << date << "\n\n";

    int n = (int)ports.size();
    bool* visited = new bool[n];
    for (int i = 0; i < n; i++) visited[i] = false;

    LinkedList<Edge> path;
    int cost = 0;
    int routeCount = 0;
    int startTime = convertToMinutes(date, "00:00");

    // Create visualization FIRST
    RouteVisualization mapViz;
    mapViz.updateLegendForConnecting();

    // Collect all routes (this will populate mapViz with routes)
    collectAllConnectingRoutes(origin, destination, startTime, visited, path, cost,
        routeCount, origin, mapViz);

    delete[] visited;

    if (routeCount == 0) {
        cout << "No connecting routes found.\n";
        cout << "\nPress Enter to continue...";
        cin.get();
        return;
    }

    cout << "\nTotal routes found: " << routeCount << "\n";
    cout << "\n=== Opening map visualization... ===\n";

    // Highlight origin and destination ports
    mapViz.highlightPort(origin);
    mapViz.highlightPort(destination);

    // Set appropriate title
    mapViz.setTitleForConnecting(origin, destination, routeCount);

    // Show the map window (this blocks until user closes it)
    mapViz.run();
}

    MultiLegRoute generateMultiLegRoute() {
    MultiLegRoute mlr;
    cout << "Enter number of stops: ";
    int n; cin >> n;
    cin.ignore();

    for (int i = 0; i < n; i++) {
        string port;
        cout << "Enter stop " << i + 1 << ": ";
        getline(cin, port);
        mlr.addStop(port);
    }

    cout << "\nYour Multi-Leg Route:\n";
    mlr.show();

    return mlr;
}
void editMultiLegRoute(MultiLegRoute& mlr) {
    while (true) {
        cout << "\nMulti-Leg Route Editing Menu\n";
        cout << "1. Add Stop (end)\n";
        cout << "2. Insert Stop Before Another\n";
        cout << "3. Remove Stop\n";
        cout << "4. Show Current Route\n";
        cout << "5. Exit Editing\n";
        cout << "Enter choice: ";

        int ch;
        cin >> ch;
        cin.ignore();

        if (ch == 1) {
            string port;
            cout << "Enter port to add: ";
            getline(cin, port);
            mlr.addStop(port);
        }
        else if (ch == 2) {
            string target, newPort;
            cout << "Insert before which port? ";
            getline(cin, target);
            cout << "Enter new port: ";
            getline(cin, newPort);
            if (!mlr.insertBefore(target, newPort))
                cout << "Target port not found.\n";
        }
        else if (ch == 3) {
            string port;
            cout << "Enter port to remove: ";
            getline(cin, port);
            if (!mlr.removeStop(port))
                cout << "Port not found.\n";
        }
        else if (ch == 4) {
            cout << "Current Route:\n";
            mlr.show();
        }
        else break;
    }
}

void addShipToQueue(const string& portName, const Ship& ship) {
    PortNode* p = findPort(portName);
    if (!p) {
        // If port doesn't exist, create it and push ship
        p = getOrCreatePort(portName);
    }
    p->dockingQueue.push(ship);
}


// =======================================================
// DFS for cheapest route
// =======================================================
void dfsCheapestRoute(const string& current, const string& destination,
    LinkedList<Edge>& path, int costSoFar, int& minCost,
    LinkedList<Edge>& bestPath, bool* visited)
{
    PortNode* p = findPort(current);
    if (!p) return;

    int idx = getPortIndex(current);
    if (idx == -1) return;

    visited[idx] = true;

    auto* eNode = p->edges.get_head();
    while (eNode) {
        Edge e = eNode->data;

        // === PREFERENCE FILTERING ===
        if (prefs.enabled) {
            if (prefs.allowSpecificCompanies) {
                bool foundCompany = false;
                auto* pc = prefs.preferredCompanies.get_head();
                while (pc) {
                    if (e.company == pc->data) { foundCompany = true; break; }
                    pc = pc->next;
                }
                if (!foundCompany) {
                    eNode = eNode->next;
                    continue;
                }
            }

            auto* bpnode = prefs.bannedPorts.get_head();
            bool banned = false;
            while (bpnode) {
                if (e.destination == bpnode->data) { banned = true; break; }
                bpnode = bpnode->next;
            }
            if (banned) { eNode = eNode->next; continue; }

            if (prefs.limitTime) {
                int travelTime = getTimeInMinutes(e.departureTime, e.arrivalTime);
                if (travelTime > prefs.maxVoyageMinutes) {
                    eNode = eNode->next;
                    continue;
                }
            }
        }

        int nextIdx = getPortIndex(e.destination);
        if (nextIdx == -1 || visited[nextIdx]) {
            eNode = eNode->next;
            continue;
        }

        int newCost = costSoFar + e.cost;

        // Prune if already more expensive than current best
        if (newCost >= minCost) {
            eNode = eNode->next;
            continue;
        }

        path.push_back(e);

        if (e.destination == destination) {
            // Found a path to destination
            if (newCost < minCost) {
                minCost = newCost;

                // ✅ PROPERLY COPY THE PATH
                bestPath.clear();
                auto* copyNode = path.get_head();
                while (copyNode) {
                    bestPath.push_back(copyNode->data);
                    copyNode = copyNode->next;
                }

                cout << "Found route with cost: $" << newCost << "\n";
            }
        }
        else {
            // Continue searching
            dfsCheapestRoute(e.destination, destination, path, newCost, minCost, bestPath, visited);
        }

        path.pop_back();
        eNode = eNode->next;
    }

    visited[idx] = false;
}




// =======================================================
// Multi-leg DFS for shortest-time route
// =======================================================
void dfsShortestTime(const string& current, const string& destination,
                     const string& earliestArrival, LinkedList<Edge>& path,
                     int timeSoFar, int& minTime, LinkedList<Edge>& bestPath,
                     bool* visited)
{
    PortNode* p = findPort(current);
    if (!p) return;

    int idxCurrent = getPortIndex(current);
    visited[idxCurrent] = true;

    auto* eNode = p->edges.get_head();
    while (eNode) {
        Edge e = eNode->data;
        // --- PREFERENCE FILTERING CHECK ---
        if (prefs.enabled) {
            // 1. Company filtering
            if (prefs.allowSpecificCompanies) {
                bool foundCompany = false;
                auto* pc = prefs.preferredCompanies.get_head();
                while (pc) {
                    if (e.company == pc->data) { foundCompany = true; break; }
                    pc = pc->next;
                }
                if (!foundCompany) {
                    eNode = eNode->next;
                    continue; // Skip this edge
                }
            }

            // 2. Banned ports
            auto* bpnode = prefs.bannedPorts.get_head();
            bool banned = false;
            while (bpnode) {
                if (e.destination == bpnode->data) { banned = true; break; }
                bpnode = bpnode->next;
            }
            if (banned) {
                eNode = eNode->next;
                continue; // Skip this edge
            }

            // 3. Max voyage time
            if (prefs.limitTime) {
                int travelTime = getTimeInMinutes(e.departureTime, e.arrivalTime);
                if (travelTime > prefs.maxVoyageMinutes) {
                    eNode = eNode->next;
                    continue; // Skip this edge
                }
            }
        }
if (prefs.enabled) {

if (prefs.allowSpecificCompanies) {
    bool foundCompany = false;
    auto* pc = prefs.preferredCompanies.get_head();
    while (pc) {
        if (e.company == pc->data) { foundCompany = true; break; }
        pc = pc->next;
    }
    if (!foundCompany) {
        eNode = eNode->next;
        continue;
    }
}


    // old: for (auto& bp : prefs.bannedPorts) { if (e.destination == bp) ... }
auto* bpnode = prefs.bannedPorts.get_head();
bool banned = false;
while (bpnode) {
    if (e.destination == bpnode->data) { banned = true; break; }
    bpnode = bpnode->next;
}
if (banned) { eNode = eNode->next; continue; }


    // 3. Max voyage time
    if (prefs.limitTime) {
        int travelTime = getTimeInMinutes(e.departureTime, e.arrivalTime);
        if (travelTime > prefs.maxVoyageMinutes) {
            eNode = eNode->next;
            continue;
        }
    }
}


        // Calculate wait time if this is not the first leg
        int waitTime = 0;
        if (!path.empty()) {
            int arrivalPrev = getTimeInMinutes(path.tail->data.departureTime, path.tail->data.arrivalTime);
            int departureCurr = getTimeInMinutes(e.departureTime, e.arrivalTime);
            if (departureCurr < arrivalPrev)
                waitTime = arrivalPrev - departureCurr;
        }

        int legTime = getTimeInMinutes(e.departureTime, e.arrivalTime) + waitTime;
        int newTimeSoFar = timeSoFar + legTime;

        path.push_back(e);

        // If destination reached, check if it's the best
        if (e.destination == destination) {
            if (newTimeSoFar < minTime) {
                minTime = newTimeSoFar;
                bestPath = path; // save current best path
            }
            path.pop_back();
            eNode = eNode->next;
            continue;
        }

        int idxNext = getPortIndex(e.destination);
        if (idxNext != -1 && !visited[idxNext]) {
            dfsShortestTime(e.destination, destination, e.arrivalTime, path, newTimeSoFar, minTime, bestPath, visited);
        }

        path.pop_back();
        eNode = eNode->next;
    }

    visited[idxCurrent] = false;
}

// =======================================================
// Wrapper function for shortest-time route
// =======================================================
void findShortestRoute(const string& origin, const string& destination) {
    cout << "\n=== DEBUG: Starting Shortest Time Route Search ===\n";
    cout << "Origin: " << origin << "\n";
    cout << "Destination: " << destination << "\n";

    // Check if ports exist
    PortNode* originPort = findPort(origin);
    PortNode* destPort = findPort(destination);

    if (!originPort) {
        cout << "ERROR: Origin port '" << origin << "' not found!\n";
        cout << "\nPress Enter to continue...";
        cin.get();
        return;
    }
    if (!destPort) {
        cout << "ERROR: Destination port '" << destination << "' not found!\n";
        cout << "\nPress Enter to continue...";
        cin.get();
        return;
    }

    cout << "Both ports found. Starting search...\n";

    int n = ports.size();
    bool* visited = new bool[n];
    for (int i = 0; i < n; i++) visited[i] = false;

    LinkedList<Edge> path, bestPath;
    int minTime = 1e9;  // Track minimum total time in minutes

    // Helper lambda to convert HH:MM to minutes
    auto timeToMinutes = [](const string& t) -> int {
        int h = 0, m = 0;
        char sep;
        istringstream iss(t);
        if (!(iss >> h >> sep >> m) || sep != ':') {
            return -1;
        }
        return h * 60 + m;
        };

    // DFS function
    function<void(const string&, int)> dfs = [&](const string& current, int currentTime) {
        int idxCurrent = getPortIndex(current);
        if (idxCurrent == -1) return;

        visited[idxCurrent] = true;

        PortNode* p = findPort(current);
        if (!p) {
            visited[idxCurrent] = false;
            return;
        }

        auto* eNode = p->edges.get_head();
        while (eNode) {
            Edge e = eNode->data;

            // === PREFERENCE FILTERING ===
            if (prefs.enabled) {
                if (prefs.allowSpecificCompanies) {
                    bool foundCompany = false;
                    auto* pc = prefs.preferredCompanies.get_head();
                    while (pc) {
                        if (e.company == pc->data) { foundCompany = true; break; }
                        pc = pc->next;
                    }
                    if (!foundCompany) {
                        eNode = eNode->next;
                        continue;
                    }
                }

                auto* bpnode = prefs.bannedPorts.get_head();
                bool banned = false;
                while (bpnode) {
                    if (e.destination == bpnode->data) { banned = true; break; }
                    bpnode = bpnode->next;
                }
                if (banned) { eNode = eNode->next; continue; }

                if (prefs.limitTime) {
                    int travelTime = getTimeInMinutes(e.departureTime, e.arrivalTime);
                    if (travelTime > prefs.maxVoyageMinutes) {
                        eNode = eNode->next;
                        continue;
                    }
                }
            }

            int depTime = timeToMinutes(e.departureTime);
            int arrTime = timeToMinutes(e.arrivalTime);
            if (arrTime < depTime) arrTime += 24 * 60;  // Handle overnight ships

            // Can only take ships departing after we arrive
            if (depTime < currentTime) {
                eNode = eNode->next;
                continue;
            }

            int idxNext = getPortIndex(e.destination);
            if (idxNext != -1 && visited[idxNext]) {
                eNode = eNode->next;
                continue;
            }

            path.push_back(e);
            int newTime = arrTime;

            if (e.destination == destination) {
                int totalTime = newTime;
                if (totalTime < minTime) {
                    minTime = totalTime;

                    // ✅ PROPERLY COPY THE PATH
                    bestPath.clear();
                    auto* copyNode = path.get_head();
                    while (copyNode) {
                        bestPath.push_back(copyNode->data);
                        copyNode = copyNode->next;
                    }

                    cout << "Found route with time: " << totalTime << " minutes\n";
                }
                path.pop_back();
                eNode = eNode->next;
                continue;
            }

            if (idxNext != -1) {
                dfs(e.destination, newTime);
            }

            path.pop_back();
            eNode = eNode->next;
        }

        visited[idxCurrent] = false;
        };

    dfs(origin, 0);

    delete[] visited;

    if (minTime == 1e9) {
        cout << "No route found from " << origin << " to " << destination << "\n";
        cout << "\nPress Enter to continue...";
        cin.get();
        return;
    }

    // PRINT TO CONSOLE
    int hours = minTime / 60;
    int minutes = minTime % 60;

    cout << "\n========== SHORTEST TIME ROUTE FOUND ==========\n";
    cout << "Total Duration: " << hours << " hours " << minutes << " minutes (" << minTime << " minutes)\n";
    cout << "Route Details:\n";
    cout << "-----------------------------------------------\n";

    string fromPort = origin;
    auto* leg = bestPath.get_head();
    int legNum = 1;

    while (leg) {
        cout << "Leg " << legNum++ << ": " << fromPort << " -> " << leg->data.destination << "\n";
        cout << "  Company: " << leg->data.company << "\n";
        cout << "  Date: " << leg->data.date << "\n";
        cout << "  Depart: " << leg->data.departureTime << " | Arrive: " << leg->data.arrivalTime << "\n";
        cout << "  Cost: $" << leg->data.cost << "\n";
        cout << "-----------------------------------------------\n";
        fromPort = leg->data.destination;
        leg = leg->next;
    }
    cout << "===============================================\n\n";

    // CREATE VISUALIZATION
    RouteVisualization mapViz;
    mapViz.setTitle("Shortest Time Route: " + origin + " -> " + destination +
        " (" + to_string(hours) + "h " + to_string(minutes) + "m)");
    mapViz.updateLegendForShortest();

    // Add the shortest path to visualization
    string currentPort = origin;
    leg = bestPath.get_head();

    while (leg) {
        Edge& e = leg->data;
        mapViz.addRoute(currentPort, e.destination, e, true); // true = highlighted
        currentPort = e.destination;
        leg = leg->next;
    }

    // Highlight ports
    mapViz.highlightPort(origin);
    mapViz.highlightPort(destination);

    // Show map
    cout << "Opening map visualization...\n";
    mapViz.run();
}
void findCheapestRoute(const string& origin, const string& destination)
{
    int n = ports.size();
    if (n == 0) {
        cout << "No ports loaded.\n";
        return;
    }

    bool* visited = new bool[n];
    for (int i = 0; i < n; i++) visited[i] = false;

    LinkedList<Edge> path, bestPath;
    int minCost = 1e9;

    dfsCheapestRoute(origin, destination, path, 0, minCost, bestPath, visited);

    delete[] visited;

    if (minCost == 1e9) {
        cout << "No route found from " << origin << " to " << destination << "\n";
        cout << "\nPress Enter to continue...";
        cin.get();
        return;
    }

    // Print to console
    cout << "\n========== CHEAPEST ROUTE FOUND ==========\n";
    cout << "Total Cost: $" << minCost << "\n";
    cout << "Route Details:\n";
    cout << "------------------------------------------\n";

    string fromPort = origin;
    auto* leg = bestPath.get_head();
    int legNum = 1;

    while (leg) {
        cout << "Leg " << legNum++ << ": " << fromPort << " -> " << leg->data.destination << "\n";
        cout << "  Company: " << leg->data.company << "\n";
        cout << "  Date: " << leg->data.date << "\n";
        cout << "  Depart: " << leg->data.departureTime << " | Arrive: " << leg->data.arrivalTime << "\n";
        cout << "  Cost: $" << leg->data.cost << "\n";
        cout << "------------------------------------------\n";
        fromPort = leg->data.destination;
        leg = leg->next;
    }
    cout << "==========================================\n\n";

    // Create visualization
    RouteVisualization mapViz;
    mapViz.setTitle("Cheapest Route: " + origin + " -> " + destination + " (Total: $" + to_string(minCost) + ")");
    mapViz.updateLegendForCheapest();

    // Add the cheapest path to visualization
    string currentPort = origin;
    leg = bestPath.get_head();

    while (leg) {
        Edge& e = leg->data;
        mapViz.addRoute(currentPort, e.destination, e, true);
        currentPort = e.destination;
        leg = leg->next;
    }

    // Highlight ports
    mapViz.highlightPort(origin);
    mapViz.highlightPort(destination);

    // Show map
    cout << "Opening map visualization...\n";
    mapViz.run();
}
void generateSubgraph(const string& filterType, const string& filterValue) {
    cout << "\n=== GENERATING SUBGRAPH ===\n";
    cout << "Filter Type: " << filterType << "\n";
    cout << "Filter Value: " << filterValue << "\n\n";

    SubgraphVisualization subgraph(filterType, filterValue);

    auto* portNode = ports.get_head();
    while (portNode) {
        PortNode& port = portNode->data;

        auto* edgeNode = port.edges.get_head();
        while (edgeNode) {
            Edge& e = edgeNode->data;

            bool isActive = false;

            if (filterType == "Company") {
                isActive = (e.company == filterValue);
            }
            else if (filterType == "Weather") {
                auto* stormNode = prefs.stormAffectedRegions.get_head();
                bool inStorm = false;
                while (stormNode) {
                    if (port.name == stormNode->data || e.destination == stormNode->data) {
                        inStorm = true;
                        break;
                    }
                    stormNode = stormNode->next;
                }
                isActive = !inStorm;
            }
            else if (filterType == "Cost") {
                int maxCost = 0;
                for (int i = 0; i < filterValue.length(); i++) {
                    maxCost = maxCost * 10 + (filterValue[i] - '0');
                }
                isActive = (e.cost <= maxCost);
            }

            subgraph.addRoute(port.name, e.destination, e, isActive);

            edgeNode = edgeNode->next;
        }
        portNode = portNode->next;
    }

    cout << "Opening subgraph visualization...\n";
    subgraph.run();
}

};

class RouteParser {
private:
    string filename;

    // Trim spaces from a string 
    string trim(const string& s) {
        int start = 0;
        int end = s.length() - 1;

        while (start <= end && s[start] == ' ') start++;
        while (end >= start && s[end] == ' ') end--;

        return s.substr(start, end - start + 1);
    }

public:
    RouteParser(const string& fname) : filename(fname) {}

    bool parseInto(Graph& graph) {
        ifstream file(filename.c_str());

        if (!file.is_open()) {
            cout << "ERROR: Unable to open Routes.txt\n";
            return false;
        }

        string origin, dest, date, depart, arrive, costStr, company;

        // Each line format:
        // HongKong Jeddah 22/12/2024 09:00 03:00 5112 Evergreen
        while (true) {
            file >> origin >> dest >> date >> depart >> arrive >> costStr >> company;
            if (file.fail()) break;  // EOF or bad read

            int cost = stoi(costStr);  // convert cost

            // Add the route into the graph
            graph.addRoute(
                trim(origin),
                trim(dest),
                trim(date),
                trim(depart),
                trim(arrive),
                cost,
                trim(company)
            );
        }

        file.close();
        return true;
    }
};

class SFMLPreferencesMenu {
private:
    sf::RenderWindow window;
    sf::Font font;

    struct Button {
        sf::RectangleShape shape;
        sf::Text text;
        int id;
        float targetY;
        float currentY;

        Button() : targetY(0), currentY(0) {}

        bool contains(sf::Vector2f point) const {
            return shape.getGlobalBounds().contains(point);
        }

        void animate(float speed = 0.15f) {
            if (currentY < targetY) {
                currentY += (targetY - currentY) * speed;
                if (currentY > targetY - 1) currentY = targetY;
            }
        }
    };

    Button buttons[7];
    sf::Text titleText;
    sf::Text infoText;
    sf::VertexArray background;
    float titleAlpha;
    bool fadeIn;

    Preferences* prefsPtr;

public:
    SFMLPreferencesMenu(Preferences* prefs)
        : window(sf::VideoMode(800, 600), "Preferences Menu"),
        titleAlpha(0), fadeIn(true), background(sf::Quads, 4),
        prefsPtr(prefs) {
        window.setFramerateLimit(60);

        if (!font.loadFromFile("arial.ttf")) {
            if (!font.loadFromFile("C:/Windows/Fonts/arial.ttf")) {
                font.loadFromFile("C:/Windows/Fonts/Arial.ttf");
            }
        }

        setupBackground();
        setupUI();
    }

    void setupBackground() {
        background[0].position = sf::Vector2f(0, 0);
        background[1].position = sf::Vector2f(800, 0);
        background[2].position = sf::Vector2f(800, 600);
        background[3].position = sf::Vector2f(0, 600);

        background[0].color = sf::Color(200, 220, 255);
        background[1].color = sf::Color(200, 220, 255);
        background[2].color = sf::Color(150, 180, 230);
        background[3].color = sf::Color(150, 180, 230);
    }

    void setupUI() {
        // Title
        titleText.setFont(font);
        titleText.setString("YOUR PREFERENCES");
        titleText.setCharacterSize(32);
        titleText.setFillColor(sf::Color(20, 80, 180, 0));
        titleText.setStyle(sf::Text::Bold);

        sf::FloatRect titleBounds = titleText.getLocalBounds();
        titleText.setOrigin(titleBounds.width / 2, titleBounds.height / 2);
        titleText.setPosition(400, 40);

        // Info text
        infoText.setFont(font);
        infoText.setCharacterSize(14);
        infoText.setFillColor(sf::Color(20, 60, 140));
        infoText.setPosition(50, 80);

        // Menu buttons
            string menuItems[] = {
            "1. Set Layover Time",
            "2. Add Preferred Company",
            "3. Avoid Specific Ports",
            "4. Add Storm-Affected Region", 
            "5. Delete All Preferences",
            "6. Display Current Preferences",
            "7. Done (Return to Main Menu)"
            };

      

        for (int i = 0; i < 7; i++) {
            buttons[i].shape.setSize(sf::Vector2f(700, 55));
            buttons[i].targetY = 150 + i * 65;
            buttons[i].currentY = -100;
            buttons[i].shape.setPosition(50, buttons[i].currentY);
            buttons[i].shape.setFillColor(sf::Color(70, 130, 210, 230));
            buttons[i].shape.setOutlineColor(sf::Color(40, 90, 160));
            buttons[i].shape.setOutlineThickness(2);

            buttons[i].text.setFont(font);
            buttons[i].text.setString(menuItems[i]);
            buttons[i].text.setCharacterSize(18);
            buttons[i].text.setFillColor(sf::Color::White);
            buttons[i].text.setStyle(sf::Text::Bold);
            buttons[i].text.setPosition(65, buttons[i].currentY + 15);
            buttons[i].id = i + 1;
        }
    }

    void updateAnimations() {
        if (fadeIn && titleAlpha < 255) {
            titleAlpha += 5;
            if (titleAlpha > 255) titleAlpha = 255;
            sf::Color currentColor = titleText.getFillColor();
            currentColor.a = (sf::Uint8)titleAlpha;
            titleText.setFillColor(currentColor);
        }

        for (int i = 0; i < 7; i++) {
            buttons[i].animate();
            buttons[i].shape.setPosition(50, buttons[i].currentY);
            buttons[i].text.setPosition(65, buttons[i].currentY + 15);
        }
    }

    void updateInfoText() {
        string info = "Current Settings:\n\n";
        info += "Layover Time: " + to_string(prefsPtr->layoverTime) + " minutes\n";

        info += "Preferred Companies: ";
        auto* pc = prefsPtr->preferredCompanies.get_head();
        if (!pc) info += "None";
        while (pc) {
            info += pc->data + " ";
            pc = pc->next;
        }
        info += "\n";

        info += "Banned Ports: ";
        auto* bp = prefsPtr->bannedPorts.get_head();
        if (!bp) info += "None";
        while (bp) {
            info += bp->data + " ";
            bp = bp->next;
        }
        info += "\n";

        // ADD THIS:
        info += "Storm Regions: ";
        auto* sr = prefsPtr->stormRegions.get_head();
        if (!sr) info += "None";
        while (sr) {
            info += sr->data + " ";
            sr = sr->next;
        }

        infoText.setString(info);
    }

    void run() {
        while (window.isOpen()) {
            sf::Event event;
            while (window.pollEvent(event)) {
                if (event.type == sf::Event::Closed) {
                    window.close();
                    return;
                }

                if (event.type == sf::Event::MouseButtonPressed) {
                    sf::Vector2f mousePos(event.mouseButton.x, event.mouseButton.y);

                    for (int i = 0; i < 7; i++) {
                        if (buttons[i].contains(mousePos)) {
                            handleChoice(buttons[i].id);
                            if (buttons[i].id == 7) {
                                window.close();
                                return;
                            }
                        }
                    }
                }

                if (event.type == sf::Event::MouseMoved) {
                    sf::Vector2f mousePos(event.mouseMove.x, event.mouseMove.y);
                    for (int i = 0; i < 7; i++) {
                        if (buttons[i].contains(mousePos)) {
                            buttons[i].shape.setFillColor(sf::Color(90, 150, 230, 240));
                            buttons[i].shape.setOutlineThickness(3);
                        }
                        else {
                            buttons[i].shape.setFillColor(sf::Color(70, 130, 210, 230));
                            buttons[i].shape.setOutlineThickness(2);
                        }
                    }
                }
            }

            updateAnimations();
            updateInfoText();

            window.clear();
            window.draw(background);
            window.draw(titleText);
            window.draw(infoText);

            for (int i = 0; i < 7; i++) {
                window.draw(buttons[i].shape);
                window.draw(buttons[i].text);
            }

            window.display();
        }
    }

    void handleChoice(int choice) {
        string input;
        int time;

        switch (choice) {
        case 1:
            cout << "\nEnter layover time (in minutes): ";
            cin >> time;
            cin.ignore();
            prefsPtr->setLayoverTime(time);
            cout << "Press Enter to continue...";
            cin.get();
            break;
        case 2:
            cout << "Name your preferred company: ";
            getline(cin, input);
            prefsPtr->addPreferredCompany(input);
            break;

        case 3:
            cout << "\nEnter port to avoid: ";
            getline(cin, input);
            prefsPtr->addBannedPort(input);
            cout << "Press Enter to continue...";
            cin.get();
            break;

        case 4:
            cout << "\nEnter storm-affected region to avoid: ";
            getline(cin, input);
            prefsPtr->addStormRegion(input);
            cout << "Press Enter to continue...";
            cin.get();
            break;

        case 5:
            prefsPtr->resetPreferences();
            cout << "Press Enter to continue...";
            cin.get();
            break;
        case 6:
            cout << "\n=== CURRENT PREFERENCES ===\n";
            prefsPtr->displayPreferences();
            cout << "\nPress Enter to continue...";
            cin.get();
            break;
        case 7:
            cout << "\nPress Enter to continue...";
            cin.get();

        }
    }
};
class SFMLRegistration {
private:
    sf::RenderWindow window;
    sf::Font font;

    sf::Text titleText;
    sf::Text labels[2]; // "Enter your name:" and "Enter your ID:"
    sf::RectangleShape inputBoxes[2];
    sf::Text inputValues[2];
    string inputStrings[2];
    int activeInput;

    sf::RectangleShape submitButton;
    sf::Text submitText;

    sf::VertexArray background;
    float titleAlpha;
    bool fadeIn;

    bool submitted;

public:
    SFMLRegistration()
        : window(sf::VideoMode(700, 500), "User Registration"),
        activeInput(-1), background(sf::Quads, 4),
        titleAlpha(0), fadeIn(true), submitted(false) {
        window.setFramerateLimit(60);

        if (!font.loadFromFile("arial.ttf")) {
            if (!font.loadFromFile("C:/Windows/Fonts/arial.ttf")) {
                font.loadFromFile("C:/Windows/Fonts/Arial.ttf");
            }
        }

        setupBackground();
        setupUI();
    }

    void setupBackground() {
        background[0].position = sf::Vector2f(0, 0);
        background[1].position = sf::Vector2f(700, 0);
        background[2].position = sf::Vector2f(700, 500);
        background[3].position = sf::Vector2f(0, 500);

        // Beautiful gradient
        background[0].color = sf::Color(200, 220, 255);
        background[1].color = sf::Color(200, 220, 255);
        background[2].color = sf::Color(150, 180, 230);
        background[3].color = sf::Color(150, 180, 230);
    }

    void setupUI() {
        // Title
        titleText.setFont(font);
        titleText.setString("WELCOME TO MARITIME ROUTE SYSTEM");
        titleText.setCharacterSize(28);
        titleText.setFillColor(sf::Color(20, 80, 180, 0)); // Start transparent
        titleText.setStyle(sf::Text::Bold);

        sf::FloatRect titleBounds = titleText.getLocalBounds();
        titleText.setOrigin(titleBounds.width / 2, titleBounds.height / 2);
        titleText.setPosition(350, 60);

        // Subtitle
        sf::Text subtitle;
        subtitle.setFont(font);
        subtitle.setString("Please register to continue");
        subtitle.setCharacterSize(16);
        subtitle.setFillColor(sf::Color(40, 100, 180));
        subtitle.setPosition(220, 100);

        // Labels and input boxes
        string labelTexts[] = { "Enter your name:", "Enter your ID:" };

        for (int i = 0; i < 2; i++) {
            labels[i].setFont(font);
            labels[i].setString(labelTexts[i]);
            labels[i].setCharacterSize(18);
            labels[i].setFillColor(sf::Color(20, 60, 140));
            labels[i].setStyle(sf::Text::Bold);
            labels[i].setPosition(80, 170 + i * 90);

            inputBoxes[i].setSize(sf::Vector2f(450, 45));
            inputBoxes[i].setPosition(125, 200 + i * 90);
            inputBoxes[i].setFillColor(sf::Color(255, 255, 255, 240));
            inputBoxes[i].setOutlineColor(sf::Color(70, 130, 220));
            inputBoxes[i].setOutlineThickness(2);

            inputValues[i].setFont(font);
            inputValues[i].setCharacterSize(16);
            inputValues[i].setFillColor(sf::Color(20, 20, 20));
            inputValues[i].setPosition(135, 210 + i * 90);
            inputStrings[i] = "";
        }

        // Submit button
        submitButton.setSize(sf::Vector2f(200, 50));
        submitButton.setPosition(250, 400);
        submitButton.setFillColor(sf::Color(70, 130, 210, 230));
        submitButton.setOutlineColor(sf::Color(40, 90, 160));
        submitButton.setOutlineThickness(3);

        submitText.setFont(font);
        submitText.setString("Register");
        submitText.setCharacterSize(20);
        submitText.setFillColor(sf::Color::White);
        submitText.setStyle(sf::Text::Bold);

        sf::FloatRect submitBounds = submitText.getLocalBounds();
        submitText.setOrigin(submitBounds.width / 2, submitBounds.height / 2);
        submitText.setPosition(350, 425);
    }

    void handleTextInput(sf::Event& event) {
        if (activeInput == -1) return;

        if (event.type == sf::Event::TextEntered) {
            if (event.text.unicode == 8) { // Backspace
                if (!inputStrings[activeInput].empty()) {
                    inputStrings[activeInput].erase(inputStrings[activeInput].size() - 1);
                }
            }
            else if (event.text.unicode < 128 && event.text.unicode != 13) {
                // Limit input length
                if (inputStrings[activeInput].length() < 30) {
                    inputStrings[activeInput] += static_cast<char>(event.text.unicode);
                }
            }
            inputValues[activeInput].setString(inputStrings[activeInput]);
        }
    }

    void updateAnimations() {
        if (fadeIn && titleAlpha < 255) {
            titleAlpha += 5;
            if (titleAlpha > 255) titleAlpha = 255;
            sf::Color currentColor = titleText.getFillColor();
            currentColor.a = (sf::Uint8)titleAlpha;
            titleText.setFillColor(currentColor);
        }
    }

    bool buttonContains(sf::Vector2f point) {
        return submitButton.getGlobalBounds().contains(point);
    }

    User* run() {
        while (window.isOpen()) {
            sf::Event event;
            while (window.pollEvent(event)) {
                if (event.type == sf::Event::Closed) {
                    window.close();
                    return nullptr;
                }

                if (event.type == sf::Event::MouseButtonPressed) {
                    sf::Vector2f mousePos(event.mouseButton.x, event.mouseButton.y);

                    // Check input boxes
                    activeInput = -1;
                    for (int i = 0; i < 2; i++) {
                        if (inputBoxes[i].getGlobalBounds().contains(mousePos)) {
                            activeInput = i;
                            inputBoxes[i].setOutlineColor(sf::Color(20, 100, 200));
                            inputBoxes[i].setOutlineThickness(3);
                        }
                        else {
                            inputBoxes[i].setOutlineColor(sf::Color(70, 130, 220));
                            inputBoxes[i].setOutlineThickness(2);
                        }
                    }

                    // Check submit button
                    if (buttonContains(mousePos)) {
                        if (!inputStrings[0].empty() && !inputStrings[1].empty()) {
                            cout << "\n=== REGISTRATION SUCCESSFUL ===\n";
                            cout << "Name: " << inputStrings[0] << "\n";
                            cout << "ID: " << inputStrings[1] << "\n";
                            cout << "===============================\n\n";

                            window.close();
                            return new User(inputStrings[0], inputStrings[1]);
                        }
                        else {
                            cout << "Please fill in both fields!\n";
                        }
                    }
                }

                handleTextInput(event);

                // Hover effect on submit button
                if (event.type == sf::Event::MouseMoved) {
                    sf::Vector2f mousePos(event.mouseMove.x, event.mouseMove.y);

                    if (buttonContains(mousePos)) {
                        submitButton.setFillColor(sf::Color(90, 150, 230, 240));
                        submitButton.setOutlineThickness(4);
                    }
                    else {
                        submitButton.setFillColor(sf::Color(70, 130, 210, 230));
                        submitButton.setOutlineThickness(3);
                    }
                }
            }

            updateAnimations();

            // Draw
            window.clear();
            window.draw(background);

            window.draw(titleText);

            for (int i = 0; i < 2; i++) {
                window.draw(labels[i]);
                window.draw(inputBoxes[i]);
                window.draw(inputValues[i]);
            }

            window.draw(submitButton);
            window.draw(submitText);

            window.display();
        }

        return nullptr;
    }
};


void showPreferencesMenu(Preferences& prefs) {
    SFMLPreferencesMenu prefMenu(&prefs);
    prefMenu.run();
}
// REPLACE THE ENTIRE SFMLMenu CLASS WITH THIS:
class SFMLMenu {
private:
    sf::RenderWindow window;
    sf::Font font;

    struct Button {
        sf::RectangleShape shape;
        sf::Text text;
        int id;
        float targetY;
        float currentY;

        Button() : targetY(0), currentY(0) {}

        bool contains(sf::Vector2f point) const {
            return shape.getGlobalBounds().contains(point);
        }

        void animate(float speed = 0.15f) {
            if (currentY < targetY) {
                currentY += (targetY - currentY) * speed;
                if (currentY > targetY - 1) currentY = targetY;
            }
        }
    };

    Button buttons[10];
    int buttonCount;
    sf::Text titleText;
    sf::Text portInputText[3];
    sf::RectangleShape inputBoxes[3];
    sf::Text inputValues[3];
    string inputStrings[3];
    int activeInput;
    bool needsInput;

    // Animation variables
    float titleAlpha;
    bool fadeIn;

    // Background gradient
    sf::VertexArray background;

public:
    SFMLMenu() : window(sf::VideoMode(800, 750), "Maritime Route System"),
        buttonCount(10), activeInput(-1), needsInput(true),
        titleAlpha(0), fadeIn(true), background(sf::Quads, 4) {
        window.setFramerateLimit(60);

        // Try multiple font locations
        if (!font.loadFromFile("arial.ttf")) {
            if (!font.loadFromFile("C:/Windows/Fonts/arial.ttf")) {
                if (!font.loadFromFile("C:/Windows/Fonts/Arial.ttf")) {
                    cout << "Warning: Could not load font.\n";
                }
            }
        }

        setupBackground();
        setupUI();
    }

    void setupBackground() {
        // Create a beautiful blue gradient background
        background[0].position = sf::Vector2f(0, 0);
        background[1].position = sf::Vector2f(800, 0);
        background[2].position = sf::Vector2f(800, 750);
        background[3].position = sf::Vector2f(0, 750);

        // Top color: Light blue
        background[0].color = sf::Color(200, 220, 255);
        background[1].color = sf::Color(200, 220, 255);

        // Bottom color: Deeper blue
        background[2].color = sf::Color(150, 180, 230);
        background[3].color = sf::Color(150, 180, 230);
    }

    void setupUI() {
        // Title with fade-in animation
        titleText.setFont(font);
        titleText.setString("MARITIME ROUTE SYSTEM");
        titleText.setCharacterSize(34);
        titleText.setFillColor(sf::Color(20, 80, 180, 0)); // Start transparent
        titleText.setStyle(sf::Text::Bold);

        // Center the title
        sf::FloatRect titleBounds = titleText.getLocalBounds();
        titleText.setOrigin(titleBounds.width / 2, titleBounds.height / 2);
        titleText.setPosition(400, 35);

        // Input labels
        string labels[] = { "Origin Port:", "Destination Port:", "Date (dd/mm/yyyy):" };
        for (int i = 0; i < 3; i++) {
            portInputText[i].setFont(font);
            portInputText[i].setString(labels[i]);
            portInputText[i].setCharacterSize(16);
            portInputText[i].setFillColor(sf::Color(20, 60, 140));
            portInputText[i].setStyle(sf::Text::Bold);
            portInputText[i].setPosition(50, 85 + i * 50);

            inputBoxes[i].setSize(sf::Vector2f(320, 38));
            inputBoxes[i].setPosition(240, 82 + i * 50);
            inputBoxes[i].setFillColor(sf::Color(255, 255, 255, 240));
            inputBoxes[i].setOutlineColor(sf::Color(70, 130, 220));
            inputBoxes[i].setOutlineThickness(2);

            inputValues[i].setFont(font);
            inputValues[i].setCharacterSize(15);
            inputValues[i].setFillColor(sf::Color(20, 20, 20));
            inputValues[i].setPosition(248, 88 + i * 50);
            inputStrings[i] = "";
        }

        // Menu buttons with slide-in animation
        string menuItems[] = {
            "1. Search Direct Routes",
            "2. Search Connecting Routes",
            "3. Book a Route",
            "4. Find Shortest Route",
            "5. Find Cheapest Route",
            "6. Find Multi-leg Route",
            "7. Manage Docking Queue",
            "8. Generate Subgraph (Filter)",
            "9. Reset Preferences",
            "10. Exit"
        };

        for (int i = 0; i < 10; i++) {
            buttons[i].shape.setSize(sf::Vector2f(700, 46));
            buttons[i].targetY = 250 + i * 49;
            buttons[i].currentY = -100; // Start off-screen
            buttons[i].shape.setPosition(50, buttons[i].currentY);
            buttons[i].shape.setFillColor(sf::Color(70, 130, 210, 230));
            buttons[i].shape.setOutlineColor(sf::Color(40, 90, 160));
            buttons[i].shape.setOutlineThickness(2);

            buttons[i].text.setFont(font);
            buttons[i].text.setString(menuItems[i]);
            buttons[i].text.setCharacterSize(17);
            buttons[i].text.setFillColor(sf::Color::White);
            buttons[i].text.setStyle(sf::Text::Bold);
            buttons[i].text.setPosition(65, buttons[i].currentY + 12);
            buttons[i].id = i + 1;
        }
    }

    void handleTextInput(sf::Event& event) {
        if (activeInput == -1) return;

        if (event.type == sf::Event::TextEntered) {
            if (event.text.unicode == 8) { // Backspace
                if (!inputStrings[activeInput].empty()) {
                    inputStrings[activeInput].erase(inputStrings[activeInput].size() - 1);
                }
            }
            else if (event.text.unicode < 128 && event.text.unicode != 13) {
                inputStrings[activeInput] += static_cast<char>(event.text.unicode);
            }
            inputValues[activeInput].setString(inputStrings[activeInput]);
        }
    }

    void setInputVisibility(bool visible) {
        needsInput = visible;
    }

    void updateAnimations() {
        // Title fade-in
        if (fadeIn && titleAlpha < 255) {
            titleAlpha += 5;
            if (titleAlpha > 255) titleAlpha = 255;
            sf::Color currentColor = titleText.getFillColor();
            currentColor.a = (sf::Uint8)titleAlpha;
            titleText.setFillColor(currentColor);
        }

        // Buttons slide-in
        for (int i = 0; i < 10; i++) {
            buttons[i].animate();
            buttons[i].shape.setPosition(50, buttons[i].currentY);
            buttons[i].text.setPosition(65, buttons[i].currentY + 12);
        }
    }

    int run(string& origin, string& destination, string& date) {
        while (window.isOpen()) {
            sf::Event event;
            while (window.pollEvent(event)) {
                if (event.type == sf::Event::Closed) {
                    window.close();
                    return 9;
                }

                if (event.type == sf::Event::MouseButtonPressed) {
                    sf::Vector2f mousePos(event.mouseButton.x, event.mouseButton.y);

                    // Check input boxes
                    if (needsInput) {
                        activeInput = -1;
                        for (int i = 0; i < 3; i++) {
                            if (inputBoxes[i].getGlobalBounds().contains(mousePos)) {
                                activeInput = i;
                                inputBoxes[i].setOutlineColor(sf::Color(20, 100, 200));
                                inputBoxes[i].setOutlineThickness(3);
                            }
                            else {
                                inputBoxes[i].setOutlineColor(sf::Color(70, 130, 220));
                                inputBoxes[i].setOutlineThickness(2);
                            }
                        }
                    }

                    // Check buttons
                    for (int i = 0; i < 10; i++) {
                        if (buttons[i].contains(mousePos)) {
                            origin = inputStrings[0];
                            destination = inputStrings[1];
                            date = inputStrings[2];
                            return buttons[i].id;
                        }
                    }
                }

                handleTextInput(event);

                // Hover effect with smooth color transition
                if (event.type == sf::Event::MouseMoved) {
                    sf::Vector2f mousePos(event.mouseMove.x, event.mouseMove.y);
                    for (int i = 0; i < 10; i++) {
                        if (buttons[i].contains(mousePos)) {
                            buttons[i].shape.setFillColor(sf::Color(90, 150, 230, 240));
                            buttons[i].shape.setOutlineThickness(3);
                        }
                        else {
                            buttons[i].shape.setFillColor(sf::Color(70, 130, 210, 230));
                            buttons[i].shape.setOutlineThickness(2);
                        }
                    }
                }
            }

            // Update animations
            updateAnimations();

            // Draw
            window.clear();
            window.draw(background); // Draw gradient background

            window.draw(titleText);

            // Draw input fields if needed
            if (needsInput) {
                for (int i = 0; i < 3; i++) {
                    window.draw(portInputText[i]);
                    window.draw(inputBoxes[i]);
                    window.draw(inputValues[i]);
                }
            }

            for (int i = 0; i < 10; i++) {
                window.draw(buttons[i].shape);
                window.draw(buttons[i].text);
            }

            window.display();
        }
        return 9;
    }
};
User* registerUser() {
    SFMLRegistration regWindow;
    User* user = regWindow.run();

    if (user) {
        SFMLMessageBox successBox("Registration Successful",
            "Welcome, " + user->name + "!\nID: " + user->id +
            "\n\nYou're successfully registered!");
        successBox.show();
    }

    return user;
}

void showMainMenu(Graph& graph, Preferences& prefs) {
    SFMLMenu menu;
    string origin, destination, date;

    while (true) {
        // Determine if we need input fields for this choice
        int choice = menu.run(origin, destination, date);

        if (choice == 10) {
            cout << "Exiting program..." << endl;
            break;
        }

        // Set input visibility for next iteration
        menu.setInputVisibility(choice != 8 && choice != 9 && choice!=10);

        // Handle choices - outputs still go to console
        switch (choice) {
        case 1:
            cout << "\n=== SEARCHING DIRECT ROUTES ===\n";
            cout << "Origin: " << origin << "\n";
            cout << "Destination: " << destination << "\n";
            cout << "Date: " << date << "\n\n";

            // Call the console version first to show preference check
            graph.showDirectRoutes(origin, destination, date);

            // Then show visualization map
            graph.showDirectRoutesWithVisualization(origin, destination, date);

            cout << "\nPress Enter to continue...";
            cin.get();
            break;
        case 2:
            cout << "\n=== SEARCHING CONNECTING ROUTES ===\n";
            cout << "Origin: " << origin << "\n";
            cout << "Destination: " << destination << "\n";
            cout << "Date: " << date << "\n\n";

            // This now includes visualization automatically
            graph.showAllConnectingRoutes(origin, destination, date);

            cout << "\nPress Enter to continue...";
            cin.get();
            break;

        case 3:
            cout << "\n=== BOOKING ROUTE ===\n";
            cout << "Origin: " << origin << "\n";
            cout << "Destination: " << destination << "\n";
            cout << "Date: " << date << "\n\n";
            graph.bookRoute(origin, destination, date);
            cout << "\nPress Enter to continue...";
            cin.get();
            break;

        case 4:
            cout << "\n=== FINDING SHORTEST ROUTE (Time-based) ===\n";
            cout << "Origin: " << origin << "\n";
            cout << "Destination: " << destination << "\n\n";
            graph.findShortestRoute(origin, destination);
            cout << "\nPress Enter to continue...";

        case 5:
            cout << "\n=== FINDING CHEAPEST ROUTE (Cost-based) ===\n";
            cout << "Origin: " << origin << "\n";
            cout << "Destination: " << destination << "\n\n";
            graph.findCheapestRoute(origin, destination);
            cout << "\nPress Enter to continue...";
            cin.get();
            break;

        case 6:
            cout << "\n=== MULTI-LEG ROUTE BUILDER ===\n";
            cout << "Origin: " << origin << "\n";
            cout << "Destination: " << destination << "\n";
            cout << "Date: " << date << "\n\n";

            graph.generateMultiLegRoute(origin, destination, date);

            cout << "\nPress Enter to continue...";
            cin.get();
            break;

        case 7: {
            string port;
            cout << "\n=== MANAGE DOCKING QUEUE ===\n";
            cout << "Enter Port Name: ";
            getline(cin, port);

            cout << "1. Add Ship to Queue\n";
            cout << "2. Process Docking Queue\n";
            cout << "Enter choice: ";
            int subChoice;
            cin >> subChoice;
            cin.ignore();

            if (subChoice == 1) {
                string shipName, arrivalTime, shipDate;
                int handling;
                cout << "Enter Ship Name: ";
                getline(cin, shipName);
                cout << "Enter Arrival Date (dd/mm/yyyy): ";
                getline(cin, shipDate);
                cout << "Enter Arrival Time (HH:MM): ";
                getline(cin, arrivalTime);
                cout << "Enter Handling Time (hours): ";
                cin >> handling;
                cin.ignore();

                graph.addShipToQueue(port, Ship(shipName, shipDate, arrivalTime, handling));
            }
            else if (subChoice == 2) {
                int slots;
                cout << "Enter number of available docking slots: ";
                cin >> slots;
                cin.ignore();
                graph.processDockingQueue(port, slots);
            }
            else {
                cout << "Invalid choice.\n";
            }
            cout << "\nPress Enter to continue...";
            cin.get();
            break;
        }
        case 8: {
            cout << "\n=== SUBGRAPH GENERATOR ===\n";
            cout << "1. Filter by Company\n";
            cout << "2. Filter by Weather (Calm routes)\n";
            cout << "3. Filter by Cost\n";
            cout << "Enter choice: ";
            int filterChoice;
            cin >> filterChoice;
            cin.ignore();

            if (filterChoice == 1) {
                string company;
                cout << "Enter company name: ";
                getline(cin, company);
                graph.generateSubgraph("Company", company);
            }
            else if (filterChoice == 2) {
                graph.generateSubgraph("Weather", "Calm");
            }
            else if (filterChoice == 3) {
                string maxCost;
                cout << "Enter maximum cost: ";
                getline(cin, maxCost);
                graph.generateSubgraph("Cost", maxCost);
            }
            else {
                cout << "Invalid choice.\n";
            }
            cout << "\nPress Enter to continue...";
            cin.get();
            break;
        }
        case 9:
            prefs.resetPreferences();
            cout << "Preferences reset." << endl;
            cout << "\nPress Enter to continue...";
            cin.get();
            break;

        default:
            cout << "Invalid choice. Try again." << endl;
        }
    }
}

int main() {
    User* user = registerUser();
    Graph graph;
    Preferences prefs;

    showPreferencesMenu(prefs);

    // SHOW LOADING WINDOW (runs for 1.5 seconds)
    cout << "Loading Routes...\n";

    SFMLLoadingWindow loadingWindow("Loading route data from Routes.txt...\nPlease wait...", false);

    // Parse routes in background
    RouteParser parser("Routes.txt");
    bool parseSuccess = parser.parseInto(graph);

    // Show loading animation
    loadingWindow.show(1.5f);

    if (!parseSuccess) {
        cout << "Failed to load routes.\n";

        SFMLMessageBox errorBox("Loading Failed",
            "Failed to load Routes.txt\nPlease check if the file exists.");
        errorBox.show();
        return 1;
    }

    cout << "Routes loaded successfully!\n";

    //  SHOW SUCCESS WINDOW 
    SFMLLoadingWindow successWindow("Routes loaded successfully!\n\nReady to search and book routes.", true);
    successWindow.show(2.0f);

    showMainMenu(graph, prefs);

    cout << "Exiting Program...\n";
    return 0;
}


