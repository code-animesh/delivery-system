#include "httplib.h"      
#include <iostream>
#include <queue>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
using namespace std;
struct Order {
    int orderId;
    string customerName;
    bool isVIP;
    int distance;
    int timestamp;
    Order(int id, string n, bool v, int d, int t)
        : orderId(id), customerName(n), isVIP(v), distance(d), timestamp(t) {}
};
struct CompareOrder {
    bool operator()(Order const& o1, Order const& o2) {
        if (o1.isVIP != o2.isVIP) return !o1.isVIP;          
        if (o1.distance != o2.distance) return o1.distance > o2.distance; 
        return o1.timestamp > o2.timestamp;                  
    }
};
priority_queue<Order, vector<Order>, CompareOrder> pq;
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
string getParam(const httplib::Params& params, const string& key) {
    auto it = params.find(key);
    if (it != params.end()) return it->second;
    return "";
}
int main() {
    httplib::Server svr;
    svr.Get("/", [](const httplib::Request&, httplib::Response& res) {
        string html = readFile("index.html");
        res.set_content(html, "text/html");
    });
    svr.Post("/add", [](const httplib::Request& req, httplib::Response& res) {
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
