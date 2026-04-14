#include <iostream>
#include <queue>
#include <string>
#include <vector>

using namespace std;

// --- DSA STRUCTURES ---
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

class DeliverySystem {
public:
    priority_queue<Order, vector<Order>, CompareOrder> pq;

    void placeOrder(int id, string name, bool vip, int dist, int time) {
        pq.push(Order(id, name, vip, dist, time));
        cout << "\n[SUCCESS] Order added to the queue!\n";
    }

    void processNextOrder() {
        if (pq.empty()) {
            cout << "\n[!] No orders pending right now.\n";
            return;
        }

        Order next = pq.top();
        pq.pop();

        cout << "\n====================================\n";
        cout << "       DISPATCHING NEXT ORDER       \n";
        cout << "====================================\n";
        cout << " Order ID : #" << next.orderId << "\n";
        cout << " Customer : " << next.customerName << (next.isVIP ? " [VIP]" : "") << "\n";
        cout << " Distance : " << next.distance << " km\n";
        cout << " Time In  : " << next.timestamp << "\n";
        cout << "====================================\n";
        cout << " Pending Orders Remaining: " << pq.size() << "\n";
    }
};

// --- INTERACTIVE MENU ---
int main() {
    DeliverySystem system;
    int choice;

    cout << "Welcome to the Priority Dispatch System\n";

    while (true) {
        cout << "\n--- MAIN MENU ---\n";
        cout << "1. Enter New Manual Order\n";
        cout << "2. Process Highest Priority Order\n";
        cout << "3. View Total Pending Orders\n";
        cout << "4. Exit System\n";
        cout << "Choose an option (1-4): ";
        
        // Check for valid input
        if (!(cin >> choice)) {
            cout << "Invalid input. Please enter a number.\n";
            cin.clear(); 
            cin.ignore(10000, '\n'); 
            continue;
        }

        if (choice == 1) {
            int id, dist, time;
            string name;
            char vipChoice;
            bool isVIP = false;

            cout << "\nEnter Order ID: ";
            cin >> id;
            cout << "Enter Customer Name: ";
            cin >> name; // Note: Use single words for names in this simple version
            cout << "Enter Distance (km): ";
            cin >> dist;
            cout << "Enter Order Timestamp (e.g., 1, 2, 3): ";
            cin >> time;
            cout << "Is this a VIP customer? (y/n): ";
            cin >> vipChoice;

            if (vipChoice == 'y' || vipChoice == 'Y') {
                isVIP = true;
            }

            system.placeOrder(id, name, isVIP, dist, time);

        } else if (choice == 2) {
            system.processNextOrder();
        } else if (choice == 3) {
            cout << "\nCurrent Pending Orders: " << system.pq.size() << "\n";
        } else if (choice == 4) {
            cout << "Exiting system. Goodbye!\n";
            break;
        } else {
            cout << "Invalid choice. Please pick a number between 1 and 4.\n";
        }
    }

    return 0;
}