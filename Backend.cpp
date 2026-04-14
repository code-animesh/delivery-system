// ============================================================
//  Priority Dispatch HTTP Server
//  Uses cpp-httplib (single header) — no other dependencies
//
//  HOW TO COMPILE:
//    1. Download httplib.h from: https://github.com/yhirose/cpp-httplib
//       (just the ONE file: httplib.h)
//    2. Place httplib.h in the SAME folder as this file
//    3. Compile:  g++ -std=c++17 -o server server.cpp -lpthread
//    4. Run:      ./server
//    5. Open browser: http://localhost:8080
// ============================================================

#include "httplib.h"      // The HTTP server library (single header)
#include <iostream>
#include <queue>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>

using namespace std;

// ─────────────────────────────────────────
//  DSA STRUCTURES (unchanged from original)
// ─────────────────────────────────────────

struct Order {
    int orderId;
    string customerName;
    bool isVIP;
    int distance;
    int timestamp;

    Order(int id, string n, bool v, int d, int t)
        : orderId(id), customerName(n), isVIP(v), distance(d), timestamp(t) {}
};

// Priority rules:
//   1. VIP customers come first
//   2. Among same VIP status → shorter distance first
//   3. Among same distance   → earlier timestamp first
struct CompareOrder {
    bool operator()(Order const& o1, Order const& o2) {
        if (o1.isVIP != o2.isVIP) return !o1.isVIP;          // VIP wins
        if (o1.distance != o2.distance) return o1.distance > o2.distance; // closer wins
        return o1.timestamp > o2.timestamp;                    // earlier wins
    }
};

// Global delivery system (shared across all HTTP requests)
priority_queue<Order, vector<Order>, CompareOrder> pq;

// ─────────────────────────────────────────
//  HELPER: Read the HTML file from disk
// ─────────────────────────────────────────
string readFile(const string& path) {
    ifstream file(path);
    if (!file.is_open()) {
        return "<h1>Error: Could not open " + path + "</h1>"
               "<p>Make sure index.html is in the same folder as the server.</p>";
    }
    stringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

// ─────────────────────────────────────────
//  HELPER: Parse URL-encoded form data
//  e.g. "orderId=1&name=Alice&distance=5"
// ─────────────────────────────────────────
string getParam(const httplib::Params& params, const string& key) {
    auto it = params.find(key);
    if (it != params.end()) return it->second;
    return "";
}

// ─────────────────────────────────────────
//  MAIN
// ─────────────────────────────────────────
int main() {
    httplib::Server svr;

    // ── Route 1: GET /  → Serve the HTML page ──────────────────
    svr.Get("/", [](const httplib::Request&, httplib::Response& res) {
        string html = readFile("index.html");
        res.set_content(html, "text/html");
    });

    // ── Route 2: POST /add → Add a new order to the queue ──────
    svr.Post("/add", [](const httplib::Request& req, httplib::Response& res) {
        // Parse form fields
        httplib::Params params;
        httplib::detail::parse_query_text(req.body, params);

        int id        = stoi(getParam(params, "orderId").empty() ? "0" : getParam(params, "orderId"));
        string name   = getParam(params, "name");
        int dist      = stoi(getParam(params, "distance").empty() ? "0" : getParam(params, "distance"));
        int timestamp = stoi(getParam(params, "timestamp").empty() ? "0" : getParam(params, "timestamp"));
        bool isVIP    = (getParam(params, "vip") == "true");

        if (name.empty() || id == 0) {
            res.set_content("ERROR: Missing required fields.", "text/plain");
            return;
        }

        pq.push(Order(id, name, isVIP, dist, timestamp));

        // Build a nice response page
        string response = R"(<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <title>Order Added</title>
    <style>
        body { font-family: 'Segoe UI', sans-serif; background: #121212; color: #fff;
               display: flex; justify-content: center; padding: 50px; }
        .box { background: #1e1e1e; padding: 30px; border-radius: 10px;
               max-width: 480px; width: 100%; box-shadow: 0 4px 15px rgba(0,0,0,0.5); }
        h2  { color: #ff4757; }
        .badge { background: #2ed573; color: #000; padding: 3px 10px;
                 border-radius: 20px; font-size: 13px; font-weight: bold; }
        a   { display: inline-block; margin-top: 20px; padding: 12px 24px;
              background: #ff4757; color: #fff; text-decoration: none;
              border-radius: 6px; font-weight: bold; }
        a:hover { background: #ff6b81; }
        p   { line-height: 1.7; }
    </style>
</head>
<body>
<div class="box">
    <h2>✅ Order Placed!</h2>
    <p>
        <b>Order ID:</b> #)" + to_string(id) + R"(<br>
        <b>Customer:</b> )" + name + (isVIP ? R"( <span class="badge">VIP</span>)" : "") + R"(<br>
        <b>Distance:</b> )" + to_string(dist) + R"( km<br>
        <b>Timestamp:</b> )" + to_string(timestamp) + R"(<br>
        <b>Queue Size:</b> )" + to_string(pq.size()) + R"( order(s) pending
    </p>
    <a href="/">← Back to Dashboard</a>
</div>
</body>
</html>)";

        res.set_content(response, "text/html");
    });

    // ── Route 3: POST /process → Dispatch highest priority order
    svr.Post("/process", [](const httplib::Request&, httplib::Response& res) {
        string response;

        if (pq.empty()) {
            response = R"(<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8"><title>No Orders</title>
    <style>
        body { font-family: 'Segoe UI', sans-serif; background: #121212; color: #fff;
               display:flex; justify-content:center; padding:50px; }
        .box { background:#1e1e1e; padding:30px; border-radius:10px;
               max-width:480px; width:100%; box-shadow:0 4px 15px rgba(0,0,0,0.5); }
        h2 { color:#ffa502; }
        a  { display:inline-block; margin-top:20px; padding:12px 24px;
             background:#ff4757; color:#fff; text-decoration:none;
             border-radius:6px; font-weight:bold; }
    </style>
</head>
<body>
<div class="box">
    <h2>⚠️ No Orders Pending</h2>
    <p>The queue is empty. Please add some orders first.</p>
    <a href="/">← Back to Dashboard</a>
</div>
</body>
</html>)";
        } else {
            Order next = pq.top();
            pq.pop();

            response = R"(<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8"><title>Order Dispatched</title>
    <style>
        body { font-family: 'Segoe UI', sans-serif; background: #121212; color: #fff;
               display:flex; justify-content:center; padding:50px; }
        .box { background:#1e1e1e; padding:30px; border-radius:10px;
               max-width:480px; width:100%; box-shadow:0 4px 15px rgba(0,0,0,0.5); }
        h2  { color: #2ed573; }
        .badge { background: #ffa502; color: #000; padding: 3px 10px;
                 border-radius: 20px; font-size: 13px; font-weight: bold; }
        .card { background: #2d2d2d; border-radius: 8px; padding: 15px;
                margin-top: 10px; line-height: 1.9; }
        a   { display:inline-block; margin-top:20px; padding:12px 24px;
              background:#ff4757; color:#fff; text-decoration:none;
              border-radius:6px; font-weight:bold; }
        a:hover { background:#ff6b81; }
    </style>
</head>
<body>
<div class="box">
    <h2>🚀 Order Dispatched!</h2>
    <div class="card">
        <b>Order ID:</b> #)" + to_string(next.orderId) + R"(<br>
        <b>Customer:</b> )" + next.customerName + (next.isVIP ? R"( <span class="badge">VIP</span>)" : "") + R"(<br>
        <b>Distance:</b> )" + to_string(next.distance) + R"( km<br>
        <b>Timestamp:</b> )" + to_string(next.timestamp) + R"(
    </div>
    <p>📦 Orders still in queue: <b>)" + to_string(pq.size()) + R"(</b></p>
    <a href="/">← Back to Dashboard</a>
</div>
</body>
</html>)";
        }

        res.set_content(response, "text/html");
    });

    // ── Start the server ────────────────────────────────────────
    cout << "====================================\n";
    cout << " Priority Dispatch Server Running\n";
    cout << " Open: http://localhost:8080\n";
    cout << "====================================\n";

    int port = 8080;
if (const char* p = getenv("PORT")) {
    port = stoi(p);
}
svr.listen("0.0.0.0", port);

    return 0;
}