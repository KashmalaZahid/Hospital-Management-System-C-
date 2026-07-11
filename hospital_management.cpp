#include <windows.h>
#include <commctrl.h>
#include <vector>
#include <string>
#include <sstream>
#include <fstream>
#include <queue>
#include <stack>
#include <algorithm>
#include <ctime>
#include <stdexcept>
#pragma comment(lib, "comctl32.lib")
using namespace std;

// ========================= SAFE PARSE HELPERS ================================

static int safeStoi(const string& s, int defaultVal = 0) {
    if (s.empty()) return defaultVal;
    try { return stoi(s); } catch (...) { return defaultVal; }
}
static int safeWtoi(const wchar_t* s, int defaultVal = 0) {
    if (!s || s[0] == L'\0') return defaultVal;
    try { return stoi(wstring(s)); } catch (...) { return defaultVal; }
}

// ========================= BUTTON / CONTROL IDs ==============================

// Sidebar nav
#define BTN_HOME            1
#define BTN_PATIENT         2
#define BTN_DOCTOR          3
#define BTN_BILLING         4
#define BTN_ROOM            5
#define BTN_WAITING         6
#define BTN_UNDO            7

// Patient sub-menu
#define BTN_ADD_PATIENT     10
#define BTN_SHOW_PATIENT    11
#define BTN_SAVE_PATIENT    12
#define BTN_SEARCH_PATIENT  13
#define BTN_DELETE_PATIENT  14
#define BTN_EDIT_PATIENT    15
#define BTN_DISCHARGE       16
#define BTN_SEARCH_NAME     17
#define BTN_SEARCH_DISEASE  18
#define BTN_DO_SEARCH_NAME  19
#define BTN_DO_SEARCH_DIS   20
#define BTN_CONFIRM_DELETE  99
#define BTN_SAVE_EDIT       98

// Doctor sub-menu
#define BTN_ADD_DOCTOR      21
#define BTN_SHOW_DOCTOR     22
#define BTN_SAVE_DOCTOR     23
#define BTN_ASSIGN_DOCTOR   24
#define BTN_DO_ASSIGN_DOC   25

// Billing
#define BTN_GENERATE_BILL   30
#define BTN_SHOW_BILLS      31
#define BTN_PRINT_BILL      32

// Room
#define BTN_ASSIGN_ROOM     40
#define BTN_SHOW_ROOMS      41
#define BTN_DO_ASSIGN_ROOM  42

// Waiting queue
#define BTN_ENQUEUE         50
#define BTN_DEQUEUE         51
#define BTN_SHOW_QUEUE      52

// Search action
#define BTN_SEARCH_ID       60

// Radio buttons
#define RDO_NORMAL          70
#define RDO_EMERGENCY       71

// Combo
#define CMB_PRIORITY        80

// Labels
#define LBL_1   100
#define LBL_2   101
#define LBL_3   102
#define LBL_4   103
#define LBL_5   104
#define LBL_6   105

// ========================= THEME COLORS ======================================

#define CLR_SIDEBAR_BG      RGB(8,   16,  38)
#define CLR_SIDEBAR_HOVER   RGB(16,  30,  65)
#define CLR_CONTENT_BG      RGB(11,  22,  50)
#define CLR_CARD_BG         RGB(18,  34,  72)
#define CLR_CARD_HOVER      RGB(22,  42,  88)
#define CLR_ACCENT_BLUE     RGB(40,  120, 255)
#define CLR_ACCENT_GOLD     RGB(255, 185, 30)
#define CLR_ACCENT_RED      RGB(220, 55,  75)
#define CLR_ACCENT_GREEN    RGB(35,  200, 115)
#define CLR_ACCENT_PURPLE   RGB(160, 75,  240)
#define CLR_TEXT_PRIMARY    RGB(225, 235, 255)
#define CLR_TEXT_SECONDARY  RGB(130, 155, 200)
#define CLR_TEXT_DIM        RGB(80,  105, 155)
#define CLR_BORDER          RGB(35,  60,  120)
#define CLR_BORDER_BRIGHT   RGB(55,  90,  170)
#define CLR_NAV_ACTIVE      RGB(40,  120, 255)
#define CLR_INPUT_BG        RGB(14,  26,  58)
#define CLR_STATUS_BG       RGB(6,   12,  28)
#define CLR_HEADER_BG       RGB(8,   18,  42)
#define CLR_SUBMENU_BG      RGB(13,  25,  55)

// ========================= LAYOUT CONSTANTS ==================================

// INCREASED window size for better layout
#define WIN_W       1280
#define WIN_H       800
#define SIDEBAR_W   240
#define CONTENT_X   (SIDEBAR_W + 1)
#define CONTENT_W   (WIN_W - SIDEBAR_W - 1)
#define STATUS_H    32
#define HEADER_H    90
#define CONTENT_H   (WIN_H - STATUS_H)

// Form layout - carefully calculated to never overlap
#define FORM_PAD    40                         // padding from content left
#define FL          (CONTENT_X + FORM_PAD)     // label x = 281
#define FLW         180                        // label width
#define FE          (FL + FLW + 10)           // edit x = 471
#define FEW         340                        // edit width (won't overflow: 471+340=811 < 1280)
#define FH          36                         // edit/field height
#define FVG         14                         // vertical gap between form rows
#define FORM_ROW    (FH + FVG)               // total row height = 50

// Sub-menu toolbar sits below header
#define TOOLBAR_Y   (HEADER_H + 8)
#define TOOLBAR_H   52

// Content area starts below toolbar (for screens with toolbars)
#define FORM_START_Y  (TOOLBAR_Y + TOOLBAR_H + 20)

// Output box geometry
#define OUT_Y       (FORM_START_Y + 5*FORM_ROW + 60)
#define OUT_H       (WIN_H - STATUS_H - OUT_Y - 12)

// Center helper
#define BTN_CENTER_X(w)  (CONTENT_X + (CONTENT_W - (w)) / 2)

// ========================= DATA STRUCTURES ===================================

struct Patient {
    int    id;
    string name;
    int    age;
    string disease;
    string type;
    int    roomNo;
    int    doctorId;
    bool   discharged;
    string admitDate;

    Patient() : id(0), age(0), roomNo(0), doctorId(0), discharged(false) {}
    Patient(int i, string n, int a, string d, string t, int r=0, int doc=0,
            bool dis=false, string dt="")
        : id(i), name(n), age(a), disease(d), type(t),
          roomNo(r), doctorId(doc), discharged(dis), admitDate(dt) {}
};

// ---- BST (Normal Patients) --------------------------------------------------

struct BSTNode {
    Patient  data;
    BSTNode* left;
    BSTNode* right;
    BSTNode(Patient p) : data(p), left(nullptr), right(nullptr) {}
};

class BST {
    BSTNode* root = nullptr;

    BSTNode* insert(BSTNode* n, Patient p) {
        if (!n) return new BSTNode(p);
        if (p.id < n->data.id) n->left  = insert(n->left,  p);
        else if (p.id > n->data.id) n->right = insert(n->right, p);
        else n->data = p;
        return n;
    }
    BSTNode* findMin(BSTNode* n) { while (n->left) n = n->left; return n; }
    BSTNode* remove(BSTNode* n, int id) {
        if (!n) return nullptr;
        if (id < n->data.id) n->left = remove(n->left, id);
        else if (id > n->data.id) n->right = remove(n->right, id);
        else {
            if (!n->left)  { BSTNode* t = n->right; delete n; return t; }
            if (!n->right) { BSTNode* t = n->left;  delete n; return t; }
            BSTNode* s = findMin(n->right);
            n->data = s->data;
            n->right = remove(n->right, s->data.id);
        }
        return n;
    }
    BSTNode* find(BSTNode* n, int id) {
        if (!n || n->data.id == id) return n;
        return id < n->data.id ? find(n->left, id) : find(n->right, id);
    }
    void inorder(BSTNode* n, vector<Patient>& v) {
        if (!n) return;
        inorder(n->left, v);
        v.push_back(n->data);
        inorder(n->right, v);
    }
    void destroy(BSTNode* n) {
        if (!n) return;
        destroy(n->left); destroy(n->right); delete n;
    }
    void searchName(BSTNode* n, const string& nm, vector<Patient>& res) {
        if (!n) return;
        searchName(n->left, nm, res);
        string lower = n->data.name, lnm = nm;
        transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
        transform(lnm.begin(), lnm.end(), lnm.begin(), ::tolower);
        if (lower.find(lnm) != string::npos) res.push_back(n->data);
        searchName(n->right, nm, res);
    }
    void searchDisease(BSTNode* n, const string& dis, vector<Patient>& res) {
        if (!n) return;
        searchDisease(n->left, dis, res);
        string lower = n->data.disease, ldis = dis;
        transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
        transform(ldis.begin(), ldis.end(), ldis.begin(), ::tolower);
        if (lower.find(ldis) != string::npos) res.push_back(n->data);
        searchDisease(n->right, dis, res);
    }
public:
    ~BST() { destroy(root); }
    void     insert(Patient p)          { root = insert(root, p); }
    void     remove(int id)             { root = remove(root, id); }
    Patient* search(int id)             { BSTNode* n = find(root, id); return n ? &n->data : nullptr; }
    void     getAll(vector<Patient>& v) { inorder(root, v); }
    bool     isEmpty()                  { return root == nullptr; }
    bool     updateRoom(int id, int r)  { BSTNode* n = find(root, id); if (n) { n->data.roomNo = r; return true; } return false; }
    bool     updateDoctor(int id, int d){ BSTNode* n = find(root, id); if (n) { n->data.doctorId = d; return true; } return false; }
    bool     setDischarged(int id)      { BSTNode* n = find(root, id); if (n) { n->data.discharged = true; return true; } return false; }
    bool     updatePatient(int id, const Patient& p) { BSTNode* n = find(root, id); if (n) { n->data = p; return true; } return false; }
    void     searchByName(const string& nm, vector<Patient>& res) { searchName(root, nm, res); }
    void     searchByDisease(const string& dis, vector<Patient>& res) { searchDisease(root, dis, res); }
    int      count() { vector<Patient> v; inorder(root, v); return (int)v.size(); }
    int      activeCount() { vector<Patient> v; inorder(root, v); int c=0; for (auto& p:v) if (!p.discharged) c++; return c; }
};

// ---- AVL Tree (Emergency Patients) -----------------------------------------

struct AVLNode {
    Patient  data;
    AVLNode* left;
    AVLNode* right;
    int      height;
    AVLNode(Patient p) : data(p), left(nullptr), right(nullptr), height(1) {}
};

class AVLTree {
    AVLNode* root = nullptr;
    int h(AVLNode* n)  { return n ? n->height : 0; }
    int bf(AVLNode* n) { return n ? h(n->left) - h(n->right) : 0; }
    void upH(AVLNode* n) { if (n) n->height = 1 + max(h(n->left), h(n->right)); }
    AVLNode* rR(AVLNode* y) { AVLNode* x=y->left; AVLNode* T=x->right; x->right=y; y->left=T; upH(y); upH(x); return x; }
    AVLNode* rL(AVLNode* x) { AVLNode* y=x->right; AVLNode* T=y->left; y->left=x; x->right=T; upH(x); upH(y); return y; }
    AVLNode* bal(AVLNode* n) {
        upH(n); int b=bf(n);
        if (b>1  && bf(n->left)>=0)  return rR(n);
        if (b>1  && bf(n->left)<0)   { n->left=rL(n->left);  return rR(n); }
        if (b<-1 && bf(n->right)<=0) return rL(n);
        if (b<-1 && bf(n->right)>0)  { n->right=rR(n->right); return rL(n); }
        return n;
    }
    AVLNode* insert(AVLNode* n, Patient p) {
        if (!n) return new AVLNode(p);
        if (p.id < n->data.id) n->left  = insert(n->left,  p);
        else if (p.id > n->data.id) n->right = insert(n->right, p);
        else n->data = p;
        return bal(n);
    }
    AVLNode* findMin(AVLNode* n) { while (n->left) n=n->left; return n; }
    AVLNode* remove(AVLNode* n, int id) {
        if (!n) return nullptr;
        if (id < n->data.id) n->left=remove(n->left,id);
        else if (id > n->data.id) n->right=remove(n->right,id);
        else {
            if (!n->left||!n->right) { AVLNode* t=n->left?n->left:n->right; delete n; return t; }
            AVLNode* s=findMin(n->right); n->data=s->data; n->right=remove(n->right,s->data.id);
        }
        return bal(n);
    }
    AVLNode* find(AVLNode* n, int id) {
        if (!n||n->data.id==id) return n;
        return id<n->data.id?find(n->left,id):find(n->right,id);
    }
    void inorder(AVLNode* n, vector<Patient>& v) {
        if (!n) return; inorder(n->left,v); v.push_back(n->data); inorder(n->right,v);
    }
    void destroy(AVLNode* n) { if (!n) return; destroy(n->left); destroy(n->right); delete n; }
    void searchName(AVLNode* n, const string& nm, vector<Patient>& res) {
        if (!n) return;
        searchName(n->left, nm, res);
        string lower = n->data.name, lnm = nm;
        transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
        transform(lnm.begin(), lnm.end(), lnm.begin(), ::tolower);
        if (lower.find(lnm) != string::npos) res.push_back(n->data);
        searchName(n->right, nm, res);
    }
    void searchDisease(AVLNode* n, const string& dis, vector<Patient>& res) {
        if (!n) return;
        searchDisease(n->left, dis, res);
        string lower = n->data.disease, ldis = dis;
        transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
        transform(ldis.begin(), ldis.end(), ldis.begin(), ::tolower);
        if (lower.find(ldis) != string::npos) res.push_back(n->data);
        searchDisease(n->right, dis, res);
    }
public:
    ~AVLTree() { destroy(root); }
    void     insert(Patient p)          { root = insert(root, p); }
    void     remove(int id)             { root = remove(root, id); }
    Patient* search(int id)             { AVLNode* n = find(root, id); return n ? &n->data : nullptr; }
    void     getAll(vector<Patient>& v) { inorder(root, v); }
    bool     isEmpty()                  { return root == nullptr; }
    bool     updateRoom(int id, int r)  { AVLNode* n = find(root, id); if (n) { n->data.roomNo = r; return true; } return false; }
    bool     updateDoctor(int id, int d){ AVLNode* n = find(root, id); if (n) { n->data.doctorId = d; return true; } return false; }
    bool     setDischarged(int id)      { AVLNode* n = find(root, id); if (n) { n->data.discharged = true; return true; } return false; }
    bool     updatePatient(int id, const Patient& p) { AVLNode* n = find(root, id); if (n) { n->data = p; return true; } return false; }
    void     searchByName(const string& nm, vector<Patient>& res) { searchName(root, nm, res); }
    void     searchByDisease(const string& dis, vector<Patient>& res) { searchDisease(root, dis, res); }
    int      count() { vector<Patient> v; inorder(root, v); return (int)v.size(); }
    int      activeCount() { vector<Patient> v; inorder(root, v); int c=0; for (auto& p:v) if (!p.discharged) c++; return c; }
};

// ---- Bill (Linked List Node) ------------------------------------------------

struct BillNode {
    int     patientId;
    string  patientName;
    string  patientType;
    int     roomCharges;
    int     doctorFee;
    int     medicineFee;
    int     total;
    string  date;
    BillNode* next;
    BillNode() : patientId(0), roomCharges(0), doctorFee(0), medicineFee(0), total(0), next(nullptr) {}
};

class BillLinkedList {
    BillNode* head = nullptr;
public:
    ~BillLinkedList() { clear(); }
    void push(BillNode* b) { b->next = head; head = b; }
    BillNode* getHead() { return head; }
    int count() { int c=0; BillNode* n=head; while(n){c++;n=n->next;} return c; }
    void clear() { while(head) { BillNode* t=head->next; delete head; head=t; } }
    BillNode* find(int pid) {
        BillNode* n = head;
        while (n) { if (n->patientId == pid) return n; n = n->next; }
        return nullptr;
    }
};

// ---- Operation Stack (Undo) -------------------------------------------------

struct Operation {
    string   type;
    Patient  patient;
    int      extraInt;
    string   description;
};

// ---- Waiting Queue ----------------------------------------------------------

struct WaitingPatient {
    string name;
    int    priority;
    string reason;
    int    ticketNo;
    bool operator>(const WaitingPatient& o) const { return priority > o.priority; }
};

// ========================= DOCTOR ============================================

struct Doctor {
    int    id;
    string name;
    string specialization;
    bool   available;
    Doctor(int i, string n, string s, bool a=true) : id(i), name(n), specialization(s), available(a) {}
};

// ========================= ROOM TRACKING =====================================

struct Room {
    int    roomNo;
    bool   occupied;
    int    patientId;
    string wing;
};

// ========================= GLOBAL STATE ======================================

BST            normalTree;
AVLTree        emergencyTree;
vector<Doctor> doctors;
BillLinkedList billList;
stack<Operation> undoStack;
priority_queue<WaitingPatient, vector<WaitingPatient>, greater<WaitingPatient>> waitingQueue;
vector<Room>   rooms;

int nextPatientID     = 1001;
int nextDoctorID      = 501;
int nextNormalRoom    = 101;
int nextEmergencyRoom = 201;
int nextTicket        = 1;
int currentScreen     = 0;

HFONT hBtnFont     = NULL;
HFONT hOutFont     = NULL;
HFONT hLblFont     = NULL;
HFONT hHeadFont    = NULL;
HFONT hSubFont     = NULL;
HFONT hCardFont    = NULL;
HFONT hNavFont     = NULL;
HFONT hToolFont    = NULL;

HWND hEdit1 = NULL, hEdit2 = NULL, hEdit3 = NULL, hEdit4 = NULL, hEdit5 = NULL;
HWND hRdoNormal = NULL, hRdoEmergency = NULL;
HWND hOutputBox = NULL;
HWND hStatusBar = NULL;
HWND hComboPrio = NULL;

// ========================= FONT HELPERS ======================================

HFONT MakeFont(int sz, int weight, bool italic, const wchar_t* face) {
    return CreateFontW(sz, 0, 0, 0, weight, italic, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, VARIABLE_PITCH, face);
}

void EnsureFonts() {
    if (!hBtnFont)  hBtnFont  = MakeFont(14, FW_SEMIBOLD, false, L"Segoe UI");
    if (!hOutFont)  hOutFont  = MakeFont(13, FW_NORMAL,   false, L"Consolas");
    if (!hLblFont)  hLblFont  = MakeFont(14, FW_NORMAL,   false, L"Segoe UI");
    if (!hHeadFont) hHeadFont = MakeFont(28, FW_BOLD,     false, L"Segoe UI");
    if (!hSubFont)  hSubFont  = MakeFont(12, FW_NORMAL,   false, L"Segoe UI");
    if (!hCardFont) hCardFont = MakeFont(30, FW_BOLD,     false, L"Segoe UI");
    if (!hNavFont)  hNavFont  = MakeFont(14, FW_SEMIBOLD, false, L"Segoe UI");
    if (!hToolFont) hToolFont = MakeFont(13, FW_SEMIBOLD, false, L"Segoe UI");
}

// ========================= CURRENT DATE STRING ===============================

string GetDateString() {
    time_t t = time(nullptr);
    char buf[32];
    struct tm lt;
    localtime_s(&lt, &t);
    strftime(buf, sizeof(buf), "%Y-%m-%d", &lt);
    return string(buf);
}

wstring GetDateTimeWString() {
    time_t t = time(nullptr);
    wchar_t buf[64];
    struct tm lt;
    localtime_s(&lt, &t);
    wcsftime(buf, 64, L"%Y-%m-%d  %H:%M:%S", &lt);
    return wstring(buf);
}

// ========================= FILE HANDLING =====================================

void SavePatientsToFile() {
    ofstream f("patients.txt");
    if (!f) return;
    vector<Patient> all;
    normalTree.getAll(all);
    emergencyTree.getAll(all);
    for (auto& p : all)
        f << p.id << "|" << p.name << "|" << p.age << "|"
          << p.disease << "|" << p.type << "|" << p.roomNo << "|"
          << p.doctorId << "|" << (p.discharged ? 1 : 0) << "|"
          << p.admitDate << "\n";
}

void LoadPatientsFromFile() {
    ifstream f("patients.txt");
    if (!f) return;
    string line;
    while (getline(f, line)) {
        if (line.empty()) continue;
        stringstream ss(line);
        string idS, name, ageS, disease, type, roomS, docS, disS, dt;
        getline(ss, idS,     '|'); getline(ss, name,    '|');
        getline(ss, ageS,    '|'); getline(ss, disease, '|');
        getline(ss, type,    '|'); getline(ss, roomS,   '|');
        getline(ss, docS,    '|'); getline(ss, disS,    '|');
        getline(ss, dt,      '|');
        if (idS.empty()) continue;
        int id = safeStoi(idS, -1); if (id <= 0) continue;
        int age = safeStoi(ageS, 0), room = safeStoi(roomS, 0);
        int doc = safeStoi(docS, 0); bool dis = safeStoi(disS, 0) != 0;
        if (type.empty()) type = "Normal";
        Patient p(id, name, age, disease, type, room, doc, dis, dt);
        if (type == "Emergency") { emergencyTree.insert(p); if (room >= nextEmergencyRoom) nextEmergencyRoom = room+1; }
        else                     { normalTree.insert(p);    if (room >= nextNormalRoom)    nextNormalRoom    = room+1; }
        if (id >= nextPatientID) nextPatientID = id+1;
    }
}

void SaveDoctorsToFile() {
    ofstream f("doctors.txt");
    if (!f) return;
    for (auto& d : doctors)
        f << d.id << "|" << d.name << "|" << d.specialization << "|" << (d.available?1:0) << "\n";
}

void LoadDoctorsFromFile() {
    ifstream f("doctors.txt");
    if (!f) return;
    string line;
    while (getline(f, line)) {
        if (line.empty()) continue;
        stringstream ss(line);
        string idS, name, spec, avS;
        getline(ss, idS, '|'); getline(ss, name, '|');
        getline(ss, spec, '|'); getline(ss, avS, '|');
        if (idS.empty()) continue;
        int id = safeStoi(idS, -1); if (id <= 0) continue;
        bool av = safeStoi(avS, 1) != 0;
        doctors.push_back(Doctor(id, name, spec, av));
        if (id >= nextDoctorID) nextDoctorID = id+1;
    }
}

void SaveBillsToFile() {
    ofstream f("bills.txt");
    if (!f) return;
    BillNode* n = billList.getHead();
    while (n) {
        f << n->patientId << "|" << n->patientName << "|" << n->patientType << "|"
          << n->roomCharges << "|" << n->doctorFee << "|" << n->medicineFee << "|"
          << n->total << "|" << n->date << "\n";
        n = n->next;
    }
}

void LoadBillsFromFile() {
    ifstream f("bills.txt");
    if (!f) return;
    string line;
    vector<string> lines;
    while (getline(f, line)) if (!line.empty()) lines.push_back(line);
    for (int i = (int)lines.size()-1; i >= 0; i--) {
        stringstream ss(lines[i]);
        string a,b,c,d,e,g,h,dt;
        getline(ss,a,'|'); getline(ss,b,'|'); getline(ss,c,'|');
        getline(ss,d,'|'); getline(ss,e,'|'); getline(ss,g,'|');
        getline(ss,h,'|'); getline(ss,dt,'|');
        BillNode* bn = new BillNode();
        bn->patientId    = safeStoi(a,0);
        bn->patientName  = b; bn->patientType = c;
        bn->roomCharges  = safeStoi(d,0); bn->doctorFee   = safeStoi(e,0);
        bn->medicineFee  = safeStoi(g,0); bn->total       = safeStoi(h,0);
        bn->date = dt;
        billList.push(bn);
    }
}

void SaveRoomsToFile() {
    ofstream f("rooms.txt");
    if (!f) return;
    for (auto& r : rooms)
        f << r.roomNo << "|" << (r.occupied?1:0) << "|" << r.patientId << "|" << r.wing << "\n";
}

void LoadRoomsFromFile() {
    rooms.clear();
    ifstream f("rooms.txt");
    if (!f) {
        for (int i = 101; i <= 130; i++) rooms.push_back({i, false, 0, "General"});
        for (int i = 201; i <= 220; i++) rooms.push_back({i, false, 0, "Emergency"});
        return;
    }
    string line;
    while (getline(f, line)) {
        if (line.empty()) continue;
        stringstream ss(line);
        string a,b,c,d;
        getline(ss,a,'|'); getline(ss,b,'|'); getline(ss,c,'|'); getline(ss,d,'|');
        rooms.push_back({safeStoi(a,0), safeStoi(b,0)!=0, safeStoi(c,0), d});
    }
}

void AutoBackup() {
    auto copyFile = [](const char* src, const char* dst) {
        ifstream in(src, ios::binary);
        ofstream out(dst, ios::binary);
        if (in && out) out << in.rdbuf();
    };
    copyFile("patients.txt", "patients_backup.txt");
    copyFile("doctors.txt",  "doctors_backup.txt");
    copyFile("bills.txt",    "bills_backup.txt");
    copyFile("rooms.txt",    "rooms_backup.txt");
}

// ========================= STATUS BAR UPDATE =================================

void UpdateStatus(HWND hwnd) {
    if (!hStatusBar) return;
    int nPat = normalTree.count() + emergencyTree.count();
    int nDoc = (int)doctors.size();
    int nBil = billList.count();
    int nWait = (int)waitingQueue.size();
    wstringstream ss;
    ss << L"   Patients: " << nPat
       << L"   \u2502   Doctors: " << nDoc
       << L"   \u2502   Bills: " << nBil
       << L"   \u2502   Waiting: " << nWait
       << L"   \u2502   " << GetDateTimeWString()
       << L"   \u2502   Auto-Save: ON";
    SetWindowTextW(hStatusBar, ss.str().c_str());
}

// ========================= HELPERS ===========================================

Patient* FindPatientByID(int id) {
    Patient* p = emergencyTree.search(id);
    if (!p) p = normalTree.search(id);
    return p;
}

void ClearControls(HWND hwnd) {
    for (int i = 10; i <= 99; i++) { HWND h=GetDlgItem(hwnd,i); if (h) DestroyWindow(h); }
    for (int i = LBL_1; i <= LBL_6; i++) { HWND h=GetDlgItem(hwnd,i); if (h) DestroyWindow(h); }
    if (hEdit1)    { DestroyWindow(hEdit1);    hEdit1    = NULL; }
    if (hEdit2)    { DestroyWindow(hEdit2);    hEdit2    = NULL; }
    if (hEdit3)    { DestroyWindow(hEdit3);    hEdit3    = NULL; }
    if (hEdit4)    { DestroyWindow(hEdit4);    hEdit4    = NULL; }
    if (hEdit5)    { DestroyWindow(hEdit5);    hEdit5    = NULL; }
    if (hOutputBox){ DestroyWindow(hOutputBox); hOutputBox = NULL; }
    if (hComboPrio){ DestroyWindow(hComboPrio); hComboPrio = NULL; }
    hRdoNormal = hRdoEmergency = NULL;
}

// ========================= WIDGET FACTORIES ==================================

HWND MakeBtn(HWND hwnd, const wchar_t* label, int id, int x, int y, int w, int h) {
    return CreateWindowW(L"BUTTON", label,
        WS_VISIBLE | WS_CHILD | BS_OWNERDRAW,
        x, y, w, h, hwnd, (HMENU)(INT_PTR)id, NULL, NULL);
}

HWND MakeLabel(HWND hwnd, const wchar_t* text, int id, int x, int y, int w, int h) {
    HWND lbl = CreateWindowW(L"STATIC", text,
        WS_VISIBLE | WS_CHILD | SS_RIGHT,
        x, y, w, h, hwnd, (HMENU)(INT_PTR)id, NULL, NULL);
    if (hLblFont) SendMessage(lbl, WM_SETFONT, (WPARAM)hLblFont, TRUE);
    return lbl;
}

HWND MakeEdit(HWND hwnd, int x, int y, int w, int h, bool multiline=false) {
    DWORD style = WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL;
    if (multiline) style |= ES_MULTILINE | ES_AUTOVSCROLL;
    HWND ed = CreateWindowW(L"EDIT", L"", style, x, y, w, h, hwnd, NULL, NULL, NULL);
    if (hLblFont) SendMessage(ed, WM_SETFONT, (WPARAM)hLblFont, TRUE);
    return ed;
}

void CreateOutputBox(HWND hwnd) {
    if (hOutputBox) { DestroyWindow(hOutputBox); hOutputBox = NULL; }
    // Dynamic output box height: fills remaining space
    int outY  = OUT_Y;
    int outH  = WIN_H - STATUS_H - outY - 10;
    if (outH < 120) outH = 120;
    hOutputBox = CreateWindowW(L"EDIT", L"",
        WS_VISIBLE | WS_CHILD | WS_VSCROLL | WS_HSCROLL | WS_BORDER |
        ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
        CONTENT_X + FORM_PAD, outY,
        CONTENT_W - FORM_PAD*2, outH,
        hwnd, NULL, NULL, NULL);
    if (hOutFont) SendMessage(hOutputBox, WM_SETFONT, (WPARAM)hOutFont, TRUE);
}

// ========================= CUSTOM BUTTON DRAWING =============================

void StyleButton(LPDRAWITEMSTRUCT dis) {
    HDC  dc = dis->hDC;
    RECT rc = dis->rcItem;
    bool pressed = (dis->itemState & ODS_SELECTED) != 0;
    bool hovered = (dis->itemState & ODS_HOTLIGHT) != 0;
    int  id = dis->CtlID;

    bool isSidebar = (id >= 1 && id <= 7);
    bool isActive  = false;
    if (id == BTN_HOME    && currentScreen == 0) isActive = true;
    if (id == BTN_PATIENT && currentScreen == 1) isActive = true;
    if (id == BTN_DOCTOR  && currentScreen == 2) isActive = true;
    if (id == BTN_BILLING && currentScreen == 3) isActive = true;
    if (id == BTN_ROOM    && currentScreen == 4) isActive = true;
    if (id == BTN_WAITING && currentScreen == 5) isActive = true;

    COLORREF bgCol, textCol, borderCol;

    if (isSidebar) {
        if (id == BTN_UNDO) {
            bgCol = pressed ? RGB(50,22,6) : (hovered ? RGB(65,30,8) : RGB(42,18,5));
            textCol = CLR_ACCENT_GOLD;
            borderCol = RGB(100,50,10);
        } else if (isActive) {
            bgCol = RGB(22, 58, 130);
            textCol = RGB(255, 255, 255);
            borderCol = CLR_ACCENT_BLUE;
        } else {
            bgCol = hovered ? CLR_SIDEBAR_HOVER : CLR_SIDEBAR_BG;
            textCol = hovered ? CLR_TEXT_PRIMARY : CLR_TEXT_SECONDARY;
            borderCol = CLR_SIDEBAR_BG;
        }

        HBRUSH br = CreateSolidBrush(bgCol);
        FillRect(dc, &rc, br); DeleteObject(br);

        // Active indicator bar (left edge)
        if (isActive) {
            HBRUSH ab = CreateSolidBrush(CLR_ACCENT_BLUE);
            RECT bar = { rc.left, rc.top+4, rc.left+4, rc.bottom-4 };
            FillRect(dc, &bar, ab); DeleteObject(ab);
        }

        // Subtle top separator line
        HPEN pen = CreatePen(PS_SOLID, 1, RGB(20,35,70));
        HPEN op = (HPEN)SelectObject(dc, pen);
        MoveToEx(dc, rc.left, rc.top, NULL);
        LineTo(dc, rc.right, rc.top);
        SelectObject(dc, op); DeleteObject(pen);

        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, textCol);
        EnsureFonts();
        HFONT oldF = (HFONT)SelectObject(dc, hNavFont);
        RECT txtRc = rc;
        txtRc.left += 22;
        DrawTextW(dc, dis->hwndItem ? (wchar_t*)SendMessage(dis->hwndItem, WM_GETTEXT, 128, 0) : L"", -1, &txtRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        // Re-get text properly
        wchar_t txt[128] = {};
        GetWindowTextW(dis->hwndItem, txt, 127);
        DrawTextW(dc, txt, -1, &txtRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        SelectObject(dc, oldF);
        return;
    }

    // Non-sidebar buttons
    if (id == BTN_DISCHARGE || id == BTN_DELETE_PATIENT || id == BTN_CONFIRM_DELETE) {
        bgCol    = pressed ? RGB(130,15,25) : (hovered ? RGB(200,40,58) : RGB(170,28,44));
        textCol  = RGB(255, 230, 235);
        borderCol= RGB(220, 70, 90);
    } else if (id == BTN_SAVE_PATIENT || id == BTN_SAVE_DOCTOR || id == BTN_SAVE_EDIT || id == BTN_DO_ASSIGN_ROOM) {
        bgCol    = pressed ? RGB(18,110,58) : (hovered ? RGB(40,210,120) : CLR_ACCENT_GREEN);
        textCol  = RGB(10, 30, 20);
        borderCol= RGB(60, 200, 120);
    } else if (id == BTN_GENERATE_BILL || id == BTN_PRINT_BILL) {
        bgCol    = pressed ? RGB(12,75,170) : (hovered ? RGB(55,135,255) : CLR_ACCENT_BLUE);
        textCol  = RGB(220, 235, 255);
        borderCol= RGB(80, 150, 255);
    } else if (id == BTN_ENQUEUE) {
        bgCol    = pressed ? RGB(100,45,175) : (hovered ? RGB(170,90,250) : CLR_ACCENT_PURPLE);
        textCol  = RGB(240, 225, 255);
        borderCol= RGB(190, 120, 255);
    } else {
        bgCol    = pressed ? RGB(15,40,95) : (hovered ? RGB(28,60,125) : CLR_CARD_BG);
        textCol  = CLR_TEXT_PRIMARY;
        borderCol= hovered ? CLR_BORDER_BRIGHT : CLR_BORDER;
    }

    // Fill background
    HBRUSH br = CreateSolidBrush(bgCol);
    FillRect(dc, &rc, br); DeleteObject(br);

    // Rounded border
    HPEN pen = CreatePen(PS_SOLID, 2, borderCol);
    HPEN oldP = (HPEN)SelectObject(dc, pen);
    HBRUSH nb = (HBRUSH)GetStockObject(NULL_BRUSH);
    HBRUSH ob = (HBRUSH)SelectObject(dc, nb);
    RoundRect(dc, rc.left, rc.top, rc.right-1, rc.bottom-1, 10, 10);
    SelectObject(dc, oldP); SelectObject(dc, ob); DeleteObject(pen);

    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, textCol);
    EnsureFonts();
    HFONT oldF = (HFONT)SelectObject(dc, hToolFont);
    wchar_t txt[128] = {};
    GetWindowTextW(dis->hwndItem, txt, 127);
    DrawTextW(dc, txt, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(dc, oldF);
    if (dis->itemState & ODS_FOCUS) DrawFocusRect(dc, &rc);
}

// ========================= SIDEBAR CREATION ==================================

void CreateSidebar(HWND hwnd) {
    // Nav items with Unicode icons
    const wchar_t* labels[] = {
        L"  \u2302  Dashboard",
        L"  \u271A  Patients",
        L"  \u2695  Doctors",
        L"  \u20B9  Billing",
        L"  \u25A6  Rooms",
        L"  \u23F1  Waiting Queue",
        L"  \u21BA  Undo Last"
    };
    int ids[] = { BTN_HOME, BTN_PATIENT, BTN_DOCTOR, BTN_BILLING,
                  BTN_ROOM, BTN_WAITING, BTN_UNDO };
    int startY = 196;
    for (int i = 0; i < 7; i++) {
        int y = startY + i * 52;
        if (i == 6) y += 16; // gap before undo
        MakeBtn(hwnd, labels[i], ids[i], 0, y, SIDEBAR_W, 48);
    }
}

// ========================= DASHBOARD DRAWING =================================

void DrawDashboard(HDC hdc, HWND hwnd) {
    EnsureFonts();

    // Card layout: 5 cards in two rows = row1: 3 cards, row2: 2 cards centered
    // Each card: w=192, gap=18, total row1 = 3*192 + 2*18 = 612; fits in CONTENT_W=1039

    int cardW = 192, cardH = 108, gapX = 18;
    int row1Count = 3, row2Count = 2;
    int row1TotalW = row1Count * cardW + (row1Count-1) * gapX;
    int row2TotalW = row2Count * cardW + (row2Count-1) * gapX;
    int row1StartX = CONTENT_X + (CONTENT_W - row1TotalW) / 2;
    int row2StartX = CONTENT_X + (CONTENT_W - row2TotalW) / 2;
    int row1Y = HEADER_H + 30;
    int row2Y = row1Y + cardH + 22;

    wstring vals[5];
    vals[0] = to_wstring(normalTree.count() + emergencyTree.count());
    vals[1] = to_wstring(normalTree.activeCount());
    vals[2] = to_wstring(emergencyTree.count());
    vals[3] = to_wstring(doctors.size());
    vals[4] = to_wstring(billList.count());

    const wchar_t* titles[] = {
        L"Total Patients",
        L"Normal Active",
        L"Emergency",
        L"Doctors",
        L"Bills Generated"
    };
    COLORREF accents[] = {
        CLR_ACCENT_BLUE,
        CLR_ACCENT_GREEN,
        CLR_ACCENT_RED,
        RGB(50, 200, 210),
        CLR_ACCENT_GOLD
    };

    auto DrawCard = [&](int x, int y, int idx) {
        RECT card = { x, y, x+cardW, y+cardH };

        // Card shadow effect
        RECT shadow = { x+4, y+4, x+cardW+4, y+cardH+4 };
        HBRUSH sb = CreateSolidBrush(RGB(3,6,15));
        FillRect(hdc, &shadow, sb); DeleteObject(sb);

        // Card background
        HBRUSH br = CreateSolidBrush(CLR_CARD_BG);
        FillRect(hdc, &card, br); DeleteObject(br);

        // Top accent bar (thicker = 6px)
        HBRUSH ab = CreateSolidBrush(accents[idx]);
        RECT bar = { x, y, x+cardW, y+6 };
        FillRect(hdc, &bar, ab); DeleteObject(ab);

        // Left side glow strip
        HBRUSH gl = CreateSolidBrush(RGB(GetRValue(accents[idx])/5,
                                         GetGValue(accents[idx])/5,
                                         GetBValue(accents[idx])/5));
        RECT glR = { x, y+6, x+2, y+cardH };
        FillRect(hdc, &glR, gl); DeleteObject(gl);

        // Border
        HPEN pen = CreatePen(PS_SOLID, 1, CLR_BORDER);
        HPEN op = (HPEN)SelectObject(hdc, pen);
        HBRUSH nb = (HBRUSH)GetStockObject(NULL_BRUSH);
        HBRUSH ob = (HBRUSH)SelectObject(hdc, nb);
        Rectangle(hdc, x, y, x+cardW, y+cardH);
        SelectObject(hdc, op); SelectObject(hdc, ob); DeleteObject(pen);

        SetBkMode(hdc, TRANSPARENT);

        // Big value number
        HFONT of = (HFONT)SelectObject(hdc, hCardFont);
        SetTextColor(hdc, accents[idx]);
        RECT vr = { x+8, y+12, x+cardW-8, y+70 };
        DrawTextW(hdc, vals[idx].c_str(), -1, &vr, DT_CENTER | DT_TOP | DT_SINGLELINE);
        SelectObject(hdc, of);

        // Title text
        of = (HFONT)SelectObject(hdc, hSubFont);
        SetTextColor(hdc, CLR_TEXT_SECONDARY);
        RECT tr = { x+8, y+72, x+cardW-8, y+cardH-6 };
        DrawTextW(hdc, titles[idx], -1, &tr, DT_CENTER | DT_TOP | DT_SINGLELINE);
        SelectObject(hdc, of);
    };

    // Row 1: 3 cards
    for (int i = 0; i < 3; i++)
        DrawCard(row1StartX + i*(cardW+gapX), row1Y, i);
    // Row 2: 2 cards centered
    for (int i = 0; i < 2; i++)
        DrawCard(row2StartX + i*(cardW+gapX), row2Y, 3+i);

    // Info bar below cards
    int infoY = row2Y + cardH + 28;
    RECT infoR = { CONTENT_X + 30, infoY, WIN_W - 30, infoY + 38 };
    HBRUSH ib = CreateSolidBrush(RGB(14,26,56));
    FillRect(hdc, &infoR, ib); DeleteObject(ib);
    HPEN ip = CreatePen(PS_SOLID, 1, CLR_BORDER);
    HPEN iop = (HPEN)SelectObject(hdc, ip);
    HBRUSH inb = (HBRUSH)GetStockObject(NULL_BRUSH);
    HBRUSH iob = (HBRUSH)SelectObject(hdc, inb);
    RoundRect(hdc, infoR.left, infoR.top, infoR.right, infoR.bottom, 6, 6);
    SelectObject(hdc, iop); SelectObject(hdc, iob); DeleteObject(ip);

    SetBkMode(hdc, TRANSPARENT);
    HFONT of2 = (HFONT)SelectObject(hdc, hSubFont);
    SetTextColor(hdc, CLR_TEXT_DIM);
    RECT itR = { infoR.left+16, infoR.top+4, infoR.right-16, infoR.bottom-4 };
    DrawTextW(hdc,
        L"Data Structures:  Normal Patients \u2192 BST (O log n avg)   \u2502   "
        L"Emergency \u2192 AVL Tree (O log n guaranteed)   \u2502   "
        L"Bills \u2192 Linked List   \u2502   Undo \u2192 Stack   \u2502   Triage \u2192 Priority Queue",
        -1, &itR, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(hdc, of2);

    // Waiting queue count pill
    int wq = (int)waitingQueue.size();
    if (wq > 0) {
        wstringstream qss;
        qss << L"  Waiting Queue: " << wq << L" patient(s)  ";
        HFONT of3 = (HFONT)SelectObject(hdc, hSubFont);
        SetTextColor(hdc, CLR_ACCENT_GOLD);
        RECT qr = { CONTENT_X + 30, infoY + 45, WIN_W - 30, infoY + 68 };
        DrawTextW(hdc, qss.str().c_str(), -1, &qr, DT_CENTER | DT_TOP);
        SelectObject(hdc, of3);
    }
}

// ========================= DRAWING ===========================================

void DrawSidebarBg(HDC hdc) {
    RECT r = { 0, 0, SIDEBAR_W, WIN_H };
    HBRUSH br = CreateSolidBrush(CLR_SIDEBAR_BG);
    FillRect(hdc, &r, br); DeleteObject(br);

    // Right border with gradient effect (2px)
    HPEN pen = CreatePen(PS_SOLID, 1, CLR_BORDER);
    HPEN op = (HPEN)SelectObject(hdc, pen);
    MoveToEx(hdc, SIDEBAR_W-1, 0, NULL); LineTo(hdc, SIDEBAR_W-1, WIN_H);
    SelectObject(hdc, op); DeleteObject(pen);
    HPEN pen2 = CreatePen(PS_SOLID, 1, RGB(20,35,75));
    op = (HPEN)SelectObject(hdc, pen2);
    MoveToEx(hdc, SIDEBAR_W, 0, NULL); LineTo(hdc, SIDEBAR_W, WIN_H);
    SelectObject(hdc, op); DeleteObject(pen2);
}

void DrawSidebarHeader(HDC hdc) {
    EnsureFonts();
    SetBkMode(hdc, TRANSPARENT);

    // Logo bg
    RECT logoR = { 0, 0, SIDEBAR_W, 192 };
    HBRUSH br = CreateSolidBrush(RGB(6, 12, 30));
    FillRect(hdc, &logoR, br); DeleteObject(br);

    // Bottom border of logo section
    HPEN pen = CreatePen(PS_SOLID, 1, CLR_BORDER);
    HPEN op = (HPEN)SelectObject(hdc, pen);
    MoveToEx(hdc, 0, 191, NULL); LineTo(hdc, SIDEBAR_W, 191);
    SelectObject(hdc, op); DeleteObject(pen);

    // Cross / medical icon (centered at top)
    int cx = SIDEBAR_W / 2;
    int iconY = 22;
    // Outer circle
    HPEN ringPen = CreatePen(PS_SOLID, 2, CLR_ACCENT_RED);
    op = (HPEN)SelectObject(hdc, ringPen);
    HBRUSH rb = CreateSolidBrush(RGB(50,10,18));
    HBRUSH ob = (HBRUSH)SelectObject(hdc, rb);
    Ellipse(hdc, cx-28, iconY, cx+28, iconY+56);
    SelectObject(hdc, op); SelectObject(hdc, ob);
    DeleteObject(ringPen); DeleteObject(rb);

    // Plus sign
    HPEN wp = CreatePen(PS_SOLID, 6, CLR_ACCENT_RED);
    op = (HPEN)SelectObject(hdc, wp);
    int my = iconY + 28;
    MoveToEx(hdc, cx, iconY+10, NULL); LineTo(hdc, cx, iconY+46);
    MoveToEx(hdc, cx-18, my, NULL);    LineTo(hdc, cx+18, my);
    SelectObject(hdc, op); DeleteObject(wp);

    // Hospital name
    HFONT hf = MakeFont(14, FW_BOLD, false, L"Segoe UI");
    HFONT of2 = (HFONT)SelectObject(hdc, hf);
    SetTextColor(hdc, CLR_TEXT_PRIMARY);
    RECT tr = { 4, 90, SIDEBAR_W-4, 115 };
    DrawTextW(hdc, L"HOSPITAL", -1, &tr, DT_CENTER | DT_TOP);
    tr.top = 113; tr.bottom = 138;
    DrawTextW(hdc, L"MANAGEMENT", -1, &tr, DT_CENTER | DT_TOP);
    tr.top = 136; tr.bottom = 160;
    SetTextColor(hdc, CLR_ACCENT_GOLD);
    DrawTextW(hdc, L"SYSTEM", -1, &tr, DT_CENTER | DT_TOP);
    SelectObject(hdc, of2); DeleteObject(hf);

    // Version / DS badge
    HFONT sf = MakeFont(10, FW_NORMAL, false, L"Segoe UI");
    of2 = (HFONT)SelectObject(hdc, sf);
    SetTextColor(hdc, CLR_TEXT_DIM);
    tr = { 4, 162, SIDEBAR_W-4, 182 };
    DrawTextW(hdc, L"v3.0  \u2502  BST \u00B7 AVL \u00B7 Queue \u00B7 Stack", -1, &tr, DT_CENTER | DT_TOP);
    SelectObject(hdc, of2); DeleteObject(sf);
}

void DrawContentBg(HDC hdc, HWND hwnd) {
    RECT rc; GetClientRect(hwnd, &rc);
    RECT cr = { SIDEBAR_W+1, 0, rc.right, rc.bottom - STATUS_H };
    HBRUSH br = CreateSolidBrush(CLR_CONTENT_BG);
    FillRect(hdc, &cr, br); DeleteObject(br);
}

void DrawContentHeader(HDC hdc) {
    EnsureFonts();
    const wchar_t* titles[] = {
        L"Dashboard",
        L"Patient Management",
        L"Doctor Management",
        L"Billing & Finance",
        L"Room Assignment",
        L"Waiting Queue"
    };
    const wchar_t* subs[] = {
        L"Live overview of all hospital activity",
        L"Add \u00B7 Search \u00B7 Edit \u00B7 Discharge   |   Normal \u2192 BST   \u00B7   Emergency \u2192 AVL Tree",
        L"Add \u00B7 View \u00B7 Assign doctors to patients",
        L"Generate \u00B7 View bills   |   History stored in Linked List",
        L"Assign \u00B7 Track room occupancy across wards",
        L"Triage-based Priority Queue   |   Critical > Urgent > Normal"
    };
    const wchar_t* badges[] = { L"HOME", L"BST+AVL", L"VECTOR", L"LINKED LIST", L"ROOMS", L"PRIORITY QUEUE" };
    COLORREF accents[] = {
        CLR_ACCENT_BLUE, CLR_ACCENT_GREEN, CLR_ACCENT_BLUE,
        CLR_ACCENT_GOLD, CLR_ACCENT_GREEN, CLR_ACCENT_RED
    };

    int sc = min(currentScreen, 5);

    // Header background
    RECT bar = { CONTENT_X, 0, WIN_W, HEADER_H };
    HBRUSH br = CreateSolidBrush(CLR_HEADER_BG);
    FillRect(hdc, &bar, br); DeleteObject(br);

    // Accent left stripe (6px)
    HBRUSH ab = CreateSolidBrush(accents[sc]);
    RECT stripe = { CONTENT_X, 0, CONTENT_X+6, HEADER_H };
    FillRect(hdc, &stripe, ab); DeleteObject(ab);

    // Subtle bottom border
    HPEN pen = CreatePen(PS_SOLID, 1, CLR_BORDER);
    HPEN op = (HPEN)SelectObject(hdc, pen);
    MoveToEx(hdc, CONTENT_X, HEADER_H-1, NULL); LineTo(hdc, WIN_W, HEADER_H-1);
    SelectObject(hdc, op); DeleteObject(pen);

    SetBkMode(hdc, TRANSPARENT);

    // Badge pill
    HFONT sf = MakeFont(11, FW_BOLD, false, L"Segoe UI");
    HFONT of = (HFONT)SelectObject(hdc, sf);
    RECT badgeR = { CONTENT_X + 25, 14, CONTENT_X + 25 + 130, 32 };
    // Draw badge bg
    HBRUSH bb = CreateSolidBrush(RGB(GetRValue(accents[sc])/6 + 15,
                                     GetGValue(accents[sc])/6 + 25,
                                     GetBValue(accents[sc])/6 + 60));
    HPEN bp = CreatePen(PS_SOLID, 1, accents[sc]);
    HPEN obp = (HPEN)SelectObject(hdc, bp);
    HBRUSH obb = (HBRUSH)SelectObject(hdc, bb);
    RoundRect(hdc, badgeR.left, badgeR.top, badgeR.right, badgeR.bottom, 12, 12);
    SelectObject(hdc, obp); SelectObject(hdc, obb);
    DeleteObject(bb); DeleteObject(bp);
    SetTextColor(hdc, accents[sc]);
    DrawTextW(hdc, badges[sc], -1, &badgeR, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(hdc, of); DeleteObject(sf);

    // Main title
    of = (HFONT)SelectObject(hdc, hHeadFont);
    SetTextColor(hdc, CLR_TEXT_PRIMARY);
    RECT tr = { CONTENT_X + 25, 30, WIN_W - 20, 70 };
    DrawTextW(hdc, titles[sc], -1, &tr, DT_LEFT | DT_TOP | DT_SINGLELINE);
    SelectObject(hdc, of);

    // Sub title
    of = (HFONT)SelectObject(hdc, hSubFont);
    SetTextColor(hdc, CLR_TEXT_SECONDARY);
    tr = { CONTENT_X + 25, 68, WIN_W - 20, HEADER_H - 6 };
    DrawTextW(hdc, subs[sc], -1, &tr, DT_LEFT | DT_TOP | DT_SINGLELINE);
    SelectObject(hdc, of);
}

void DrawStatusBar(HDC hdc, HWND hwnd) {
    RECT rc; GetClientRect(hwnd, &rc);
    RECT sb = { 0, rc.bottom - STATUS_H, rc.right, rc.bottom };
    HBRUSH br = CreateSolidBrush(CLR_STATUS_BG);
    FillRect(hdc, &sb, br); DeleteObject(br);
    HPEN pen = CreatePen(PS_SOLID, 1, CLR_BORDER);
    HPEN op = (HPEN)SelectObject(hdc, pen);
    MoveToEx(hdc, 0, rc.bottom-STATUS_H, NULL); LineTo(hdc, rc.right, rc.bottom-STATUS_H);
    SelectObject(hdc, op); DeleteObject(pen);
}

// ========================= TOOLBAR DRAWING ===================================

// Draw a subtle toolbar band below the header
void DrawToolbarBg(HDC hdc) {
    RECT tb = { CONTENT_X, HEADER_H, WIN_W, HEADER_H + TOOLBAR_H + 16 };
    HBRUSH br = CreateSolidBrush(CLR_SUBMENU_BG);
    FillRect(hdc, &tb, br); DeleteObject(br);
    HPEN pen = CreatePen(PS_SOLID, 1, CLR_BORDER);
    HPEN op = (HPEN)SelectObject(hdc, pen);
    MoveToEx(hdc, CONTENT_X, HEADER_H + TOOLBAR_H + 15, NULL);
    LineTo(hdc, WIN_W, HEADER_H + TOOLBAR_H + 15);
    SelectObject(hdc, op); DeleteObject(pen);
}

// ========================= TOOLBAR MENUS =====================================
// Each menu places buttons in a single row inside the toolbar band.
// TOOLBAR_Y = HEADER_H + 8 = 98
// Button height = TOOLBAR_H = 52  => max button h we use = 40, centered vertically

#define TB_BTN_H    40
#define TB_BTN_Y    (TOOLBAR_Y + (TOOLBAR_H - TB_BTN_H) / 2)

void CreatePatientMenu(HWND hwnd) {
    // 8 buttons in 2 rows of 4 inside toolbar area
    // Row 1: Add, Show All, Search ID, Search Name
    // Row 2: Search Disease, Edit, Discharge, Delete
    int bw = 185, gap = 10;
    int x0 = CONTENT_X + FORM_PAD;
    int y1 = TOOLBAR_Y;
    int y2 = TOOLBAR_Y + 48;

    // Row 1
    MakeBtn(hwnd, L"\u271A  Add Patient",    BTN_ADD_PATIENT,    x0 + 0*(bw+gap), y1, bw, 42);
    MakeBtn(hwnd, L"\u25A4  Show All",       BTN_SHOW_PATIENT,   x0 + 1*(bw+gap), y1, bw, 42);
    MakeBtn(hwnd, L"\u2315  Search by ID",   BTN_SEARCH_PATIENT, x0 + 2*(bw+gap), y1, bw, 42);
    MakeBtn(hwnd, L"\u2315  Search by Name", BTN_SEARCH_NAME,    x0 + 3*(bw+gap), y1, bw, 42);
    // Row 2
    MakeBtn(hwnd, L"\u2315  Search Disease", BTN_SEARCH_DISEASE, x0 + 0*(bw+gap), y2, bw, 42);
    MakeBtn(hwnd, L"\u270E  Edit Patient",   BTN_EDIT_PATIENT,   x0 + 1*(bw+gap), y2, bw, 42);
    MakeBtn(hwnd, L"\u2714  Discharge",      BTN_DISCHARGE,      x0 + 2*(bw+gap), y2, bw, 42);
    MakeBtn(hwnd, L"\u2716  Delete by ID",   BTN_DELETE_PATIENT, x0 + 3*(bw+gap), y2, bw, 42);
}

void CreateDoctorMenu(HWND hwnd) {
    int bw = 220, gap = 14;
    int x0 = CONTENT_X + FORM_PAD;
    MakeBtn(hwnd, L"\u271A  Add Doctor",    BTN_ADD_DOCTOR,    x0,              TB_BTN_Y, bw, TB_BTN_H);
    MakeBtn(hwnd, L"\u25A4  Show Doctors",  BTN_SHOW_DOCTOR,   x0+(bw+gap),    TB_BTN_Y, bw, TB_BTN_H);
    MakeBtn(hwnd, L"\u2295  Assign Doctor", BTN_ASSIGN_DOCTOR, x0+2*(bw+gap),  TB_BTN_Y, bw, TB_BTN_H);
}

// ========================= FORMS =============================================
// All forms now start at FORM_START_Y so they never overlap the toolbar buttons.
// FORM_START_Y = TOOLBAR_Y + TOOLBAR_H + 20 = 98 + 52 + 20 = 170
// But patient menu now has 2 rows, so push FORM_START_Y lower for patient screen.

#define PAT_FORM_START_Y  (TOOLBAR_Y + 48 + 42 + 20)  // two rows + gap = 208

void CreatePatientForm(HWND hwnd) {
    ClearControls(hwnd);
    int cy = PAT_FORM_START_Y;

    // Type radios
    MakeLabel(hwnd, L"Patient Type:", LBL_4, FL, cy+4, FLW, 28);
    hRdoNormal    = CreateWindowW(L"BUTTON", L"Normal",
        WS_VISIBLE|WS_CHILD|BS_AUTORADIOBUTTON|WS_GROUP,
        FE, cy, 110, 30, hwnd, (HMENU)RDO_NORMAL, NULL, NULL);
    hRdoEmergency = CreateWindowW(L"BUTTON", L"Emergency",
        WS_VISIBLE|WS_CHILD|BS_AUTORADIOBUTTON,
        FE+120, cy, 130, 30, hwnd, (HMENU)RDO_EMERGENCY, NULL, NULL);
    SendMessage(hRdoNormal, BM_SETCHECK, BST_CHECKED, 0);
    if (hLblFont) {
        SendMessage(hRdoNormal,    WM_SETFONT, (WPARAM)hLblFont, TRUE);
        SendMessage(hRdoEmergency, WM_SETFONT, (WPARAM)hLblFont, TRUE);
    }

    cy += FORM_ROW + 4;
    MakeLabel(hwnd, L"Patient Name:", LBL_1, FL, cy+4, FLW, 28);
    hEdit1 = MakeEdit(hwnd, FE, cy, FEW, FH);

    cy += FORM_ROW;
    MakeLabel(hwnd, L"Age (1-120):", LBL_2, FL, cy+4, FLW, 28);
    hEdit2 = MakeEdit(hwnd, FE, cy, 140, FH);

    cy += FORM_ROW;
    MakeLabel(hwnd, L"Disease / Condition:", LBL_3, FL, cy+4, FLW, 28);
    hEdit3 = MakeEdit(hwnd, FE, cy, FEW, FH);

    cy += FORM_ROW + 10;
    int btnW = 220, btnH = 46;
    MakeBtn(hwnd, L"\u2714  SAVE PATIENT", BTN_SAVE_PATIENT, BTN_CENTER_X(btnW), cy, btnW, btnH);
}

void CreateEditForm(HWND hwnd, Patient* p) {
    ClearControls(hwnd);
    if (!p) return;
    int cy = PAT_FORM_START_Y;

    // ID display label
    wstring idlbl = L"Editing Patient  ID: " + to_wstring(p->id);
    HWND idH = CreateWindowW(L"STATIC", idlbl.c_str(),
        WS_VISIBLE|WS_CHILD,
        FL, cy, FLW+FEW, 26, hwnd, (HMENU)(LBL_5), NULL, NULL);
    if (hLblFont) SendMessage(idH, WM_SETFONT, (WPARAM)hLblFont, TRUE);

    cy += FORM_ROW;
    MakeLabel(hwnd, L"New Name:", LBL_1, FL, cy+4, FLW, 28);
    hEdit1 = MakeEdit(hwnd, FE, cy, FEW, FH);
    SetWindowTextA(hEdit1, p->name.c_str());

    cy += FORM_ROW;
    MakeLabel(hwnd, L"New Age:", LBL_2, FL, cy+4, FLW, 28);
    hEdit2 = MakeEdit(hwnd, FE, cy, 140, FH);
    SetWindowTextA(hEdit2, to_string(p->age).c_str());

    cy += FORM_ROW;
    MakeLabel(hwnd, L"New Disease:", LBL_3, FL, cy+4, FLW, 28);
    hEdit3 = MakeEdit(hwnd, FE, cy, FEW, FH);
    SetWindowTextA(hEdit3, p->disease.c_str());

    // Hidden ID field
    hEdit4 = MakeEdit(hwnd, 0, -100, 1, 1);
    SetWindowTextA(hEdit4, to_string(p->id).c_str());

    cy += FORM_ROW + 10;
    int btnW = 220, btnH = 46;
    MakeBtn(hwnd, L"\u2714  SAVE CHANGES", BTN_SAVE_EDIT, BTN_CENTER_X(btnW), cy, btnW, btnH);
}

void CreateDoctorForm(HWND hwnd) {
    ClearControls(hwnd);
    int cy = FORM_START_Y;

    MakeLabel(hwnd, L"Doctor Name:", LBL_1, FL, cy+4, FLW, 28);
    hEdit1 = MakeEdit(hwnd, FE, cy, FEW, FH);

    cy += FORM_ROW;
    MakeLabel(hwnd, L"Specialization:", LBL_2, FL, cy+4, FLW, 28);
    hEdit2 = MakeEdit(hwnd, FE, cy, FEW, FH);

    cy += FORM_ROW + 10;
    int btnW = 220, btnH = 46;
    MakeBtn(hwnd, L"\u2714  SAVE DOCTOR", BTN_SAVE_DOCTOR, BTN_CENTER_X(btnW), cy, btnW, btnH);
}

void CreateBillingForm(HWND hwnd) {
    ClearControls(hwnd);
    int cy = FORM_START_Y;

    MakeLabel(hwnd, L"Patient ID:", LBL_1, FL, cy+4, FLW, 28);
    hEdit1 = MakeEdit(hwnd, FE, cy, 200, FH);

    cy += FORM_ROW + 10;
    int btnW = 210, btnH = 46, gap = 18;
    int totalW = 2*btnW + gap;
    int startX = BTN_CENTER_X(totalW);
    MakeBtn(hwnd, L"\  GENERATE BILL",  BTN_GENERATE_BILL, startX,       cy, btnW, btnH);
    MakeBtn(hwnd, L"\  SHOW ALL BILLS", BTN_SHOW_BILLS,    startX+btnW+gap, cy, btnW, btnH);

    // Output box well below buttons
    if (hOutputBox) { DestroyWindow(hOutputBox); hOutputBox = NULL; }
    int outY = cy + btnH + 20;
    int outH = WIN_H - STATUS_H - outY - 10;
    if (outH < 120) outH = 120;
    hOutputBox = CreateWindowW(L"EDIT", L"",
        WS_VISIBLE | WS_CHILD | WS_VSCROLL | WS_HSCROLL | WS_BORDER |
        ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
        CONTENT_X + FORM_PAD, outY, CONTENT_W - FORM_PAD*2, outH,
        hwnd, NULL, NULL, NULL);
    if (hOutFont) SendMessage(hOutputBox, WM_SETFONT, (WPARAM)hOutFont, TRUE);
}

void CreateRoomForm(HWND hwnd) {
    ClearControls(hwnd);
    int cy = FORM_START_Y;

    MakeLabel(hwnd, L"Patient ID:", LBL_1, FL, cy+4, FLW, 28);
    hEdit1 = MakeEdit(hwnd, FE, cy, 200, FH);

    cy += FORM_ROW + 10;
    int btnW = 210, btnH = 46, gap = 18;
    int totalW = 2*btnW + gap;
    int startX = BTN_CENTER_X(totalW);
    MakeBtn(hwnd, L"\u25A6  ASSIGN ROOM",    BTN_DO_ASSIGN_ROOM, startX,        cy, btnW, btnH);
    MakeBtn(hwnd, L"\u25A4  SHOW ALL ROOMS", BTN_SHOW_ROOMS,     startX+btnW+gap, cy, btnW, btnH);

    if (hOutputBox) { DestroyWindow(hOutputBox); hOutputBox = NULL; }
    int outY = cy + btnH + 20;
    int outH = WIN_H - STATUS_H - outY - 10;
    if (outH < 120) outH = 120;
    hOutputBox = CreateWindowW(L"EDIT", L"",
        WS_VISIBLE | WS_CHILD | WS_VSCROLL | WS_HSCROLL | WS_BORDER |
        ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
        CONTENT_X + FORM_PAD, outY, CONTENT_W - FORM_PAD*2, outH,
        hwnd, NULL, NULL, NULL);
    if (hOutFont) SendMessage(hOutputBox, WM_SETFONT, (WPARAM)hOutFont, TRUE);
}

void CreateWaitingForm(HWND hwnd) {
    ClearControls(hwnd);
    int cy = FORM_START_Y;

    MakeLabel(hwnd, L"Patient Name:", LBL_1, FL, cy+4, FLW, 28);
    hEdit1 = MakeEdit(hwnd, FE, cy, FEW, FH);

    cy += FORM_ROW;
    MakeLabel(hwnd, L"Reason:", LBL_2, FL, cy+4, FLW, 28);
    hEdit2 = MakeEdit(hwnd, FE, cy, FEW, FH);

    cy += FORM_ROW;
    MakeLabel(hwnd, L"Priority Level:", LBL_3, FL, cy+4, FLW, 28);
    hComboPrio = CreateWindowW(L"COMBOBOX", L"",
        WS_VISIBLE|WS_CHILD|CBS_DROPDOWNLIST|WS_VSCROLL,
        FE, cy, 260, 130, hwnd, (HMENU)CMB_PRIORITY, NULL, NULL);
    if (hLblFont) SendMessage(hComboPrio, WM_SETFONT, (WPARAM)hLblFont, TRUE);
    SendMessageW(hComboPrio, CB_ADDSTRING, 0, (LPARAM)L"1 \u2014 Critical (Immediate)");
    SendMessageW(hComboPrio, CB_ADDSTRING, 0, (LPARAM)L"2 \u2014 Urgent");
    SendMessageW(hComboPrio, CB_ADDSTRING, 0, (LPARAM)L"3 \u2014 Normal");
    SendMessageW(hComboPrio, CB_SETCURSEL, 2, 0);

    cy += FORM_ROW + 10;
    int btnW = 200, btnH = 46, gap = 14;
    int totalW = 3*btnW + 2*gap;
    int startX = BTN_CENTER_X(totalW);
    MakeBtn(hwnd, L"\u271A  ADD TO QUEUE",  BTN_ENQUEUE,    startX,             cy, btnW, btnH);
    MakeBtn(hwnd, L"\u25B6  DEQUEUE NEXT",  BTN_DEQUEUE,    startX+btnW+gap,    cy, btnW, btnH);
    MakeBtn(hwnd, L"\u25A4  SHOW QUEUE",    BTN_SHOW_QUEUE, startX+2*(btnW+gap), cy, btnW, btnH);

    if (hOutputBox) { DestroyWindow(hOutputBox); hOutputBox = NULL; }
    int outY = cy + btnH + 18;
    int outH = WIN_H - STATUS_H - outY - 10;
    if (outH < 100) outH = 100;
    hOutputBox = CreateWindowW(L"EDIT", L"",
        WS_VISIBLE | WS_CHILD | WS_VSCROLL | WS_HSCROLL | WS_BORDER |
        ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
        CONTENT_X + FORM_PAD, outY, CONTENT_W - FORM_PAD*2, outH,
        hwnd, NULL, NULL, NULL);
    if (hOutFont) SendMessage(hOutputBox, WM_SETFONT, (WPARAM)hOutFont, TRUE);
}

// Generic single-field search form
void CreateSearchFormID(HWND hwnd, const wchar_t* lbl, int btnID) {
    ClearControls(hwnd);
    int cy = PAT_FORM_START_Y;

    MakeLabel(hwnd, lbl, LBL_1, FL, cy+4, FLW, 28);
    hEdit1 = MakeEdit(hwnd, FE, cy, 240, FH);

    cy += FORM_ROW + 10;
    int btnW = 200, btnH = 46;
    MakeBtn(hwnd, L"\u2315  SEARCH", btnID, BTN_CENTER_X(btnW), cy, btnW, btnH);

    if (hOutputBox) { DestroyWindow(hOutputBox); hOutputBox = NULL; }
    int outY = cy + btnH + 18;
    int outH = WIN_H - STATUS_H - outY - 10;
    if (outH < 120) outH = 120;
    hOutputBox = CreateWindowW(L"EDIT", L"",
        WS_VISIBLE | WS_CHILD | WS_VSCROLL | WS_HSCROLL | WS_BORDER |
        ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
        CONTENT_X + FORM_PAD, outY, CONTENT_W - FORM_PAD*2, outH,
        hwnd, NULL, NULL, NULL);
    if (hOutFont) SendMessage(hOutputBox, WM_SETFONT, (WPARAM)hOutFont, TRUE);
}

void CreateAssignDoctorForm(HWND hwnd) {
    ClearControls(hwnd);
    int cy = FORM_START_Y;

    MakeLabel(hwnd, L"Patient ID:", LBL_1, FL, cy+4, FLW, 28);
    hEdit1 = MakeEdit(hwnd, FE, cy, 200, FH);

    cy += FORM_ROW;
    MakeLabel(hwnd, L"Doctor ID:", LBL_2, FL, cy+4, FLW, 28);
    hEdit2 = MakeEdit(hwnd, FE, cy, 200, FH);

    cy += FORM_ROW + 10;
    int btnW = 220, btnH = 46;
    MakeBtn(hwnd, L"\u2295  ASSIGN DOCTOR", BTN_DO_ASSIGN_DOC, BTN_CENTER_X(btnW), cy, btnW, btnH);

    if (hOutputBox) { DestroyWindow(hOutputBox); hOutputBox = NULL; }
    int outY = cy + btnH + 18;
    int outH = WIN_H - STATUS_H - outY - 10;
    if (outH < 120) outH = 120;
    hOutputBox = CreateWindowW(L"EDIT", L"",
        WS_VISIBLE | WS_CHILD | WS_VSCROLL | WS_HSCROLL | WS_BORDER |
        ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
        CONTENT_X + FORM_PAD, outY, CONTENT_W - FORM_PAD*2, outH,
        hwnd, NULL, NULL, NULL);
    if (hOutFont) SendMessage(hOutputBox, WM_SETFONT, (WPARAM)hOutFont, TRUE);

    // Show doctor list
    if (hOutputBox) {
        wstringstream ss;
        ss << L"Available Doctors:\r\n";
        ss << L"--------------------------------------------------\r\n";
        for (auto& d : doctors)
            ss << L"  ID " << d.id << L"  |  "
               << wstring(d.name.begin(), d.name.end()) << L"  |  "
               << wstring(d.specialization.begin(), d.specialization.end())
               << L"  |  " << (d.available?L"Available":L"Busy") << L"\r\n";
        if (doctors.empty()) ss << L"  No doctors on record. Add doctors first.\r\n";
        SetWindowTextW(hOutputBox, ss.str().c_str());
    }
}

// ========================= OPERATIONS ========================================

void AddPatient(HWND hwnd) {
    wchar_t nameW[100]={}, ageW[50]={}, diseaseW[100]={};
    GetWindowTextW(hEdit1, nameW, 100);
    GetWindowTextW(hEdit2, ageW, 50);
    GetWindowTextW(hEdit3, diseaseW, 100);

    string type = "Normal";
    if (hRdoEmergency && SendMessage(hRdoEmergency, BM_GETCHECK, 0, 0)==BST_CHECKED)
        type = "Emergency";

    wstring wsN(nameW), wsD(diseaseW);
    string name(wsN.begin(),wsN.end()), disease(wsD.begin(),wsD.end());
    if (name.empty()) { MessageBoxW(hwnd, L"Patient name is required.", L"Validation Error", MB_OK|MB_ICONWARNING); return; }

    int age = safeWtoi(ageW, 0);
    if (age < 1 || age > 120) { MessageBoxW(hwnd, L"Age must be between 1 and 120.", L"Validation Error", MB_OK|MB_ICONWARNING); return; }

    int id = nextPatientID++;
    Patient p(id, name, age, disease, type, 0, 0, false, GetDateString());
    if (type=="Emergency") emergencyTree.insert(p);
    else                   normalTree.insert(p);
    SavePatientsToFile();

    Operation op; op.type="ADD_PATIENT"; op.patient=p;
    op.description = "Added patient " + name + " (ID:" + to_string(id) + ")";
    undoStack.push(op);

    wstring msg = L"Patient Added Successfully!\n\nID      : " + to_wstring(id) +
                  L"\nName    : " + wsN +
                  L"\nType    : " + wstring(type.begin(),type.end()) +
                  L"\nDate    : " + wstring(p.admitDate.begin(),p.admitDate.end()) +
                  L"\n\nTree    : " + (type=="Emergency"?L"AVL Tree (O log n guaranteed)":L"BST (O log n average)");
    MessageBoxW(hwnd, msg.c_str(), L"Success", MB_OK|MB_ICONINFORMATION);
}

void EditPatient(HWND hwnd) {
    wchar_t idW[50]={};
    GetWindowTextW(hEdit4, idW, 50);
    int id = safeWtoi(idW, 0);
    if (id<=0) { MessageBoxW(hwnd, L"Invalid patient ID.", L"Error", MB_OK|MB_ICONERROR); return; }

    wchar_t nameW[100]={}, ageW[50]={}, disW[100]={};
    GetWindowTextW(hEdit1, nameW, 100);
    GetWindowTextW(hEdit2, ageW, 50);
    GetWindowTextW(hEdit3, disW, 100);
    wstring wsN(nameW), wsD(disW);
    string name(wsN.begin(),wsN.end()), dis(wsD.begin(),wsD.end());
    int age = safeWtoi(ageW, 0);
    if (age<1||age>120) { MessageBoxW(hwnd, L"Age must be 1-120.", L"Validation", MB_OK|MB_ICONWARNING); return; }

    Patient* p = FindPatientByID(id);
    if (!p) { MessageBoxW(hwnd, L"Patient not found.", L"Error", MB_OK|MB_ICONERROR); return; }

    Operation op; op.type="EDIT_PATIENT"; op.patient=*p;
    op.description = "Edited patient ID:" + to_string(id);
    undoStack.push(op);

    p->name = name; p->age = age; p->disease = dis;
    SavePatientsToFile();
    MessageBoxW(hwnd, L"Patient updated successfully.", L"Updated", MB_OK|MB_ICONINFORMATION);
}

void ShowAllPatients(HWND hwnd) {
    if (!hOutputBox) CreateOutputBox(hwnd);
    wstringstream ss;
    ss << L"========== ALL PATIENTS (In-Order by ID) ==========\r\n\r\n";
    ss << L">>> EMERGENCY PATIENTS  [AVL Tree - O(log n) guaranteed] <<<\r\n";
    ss << L"----------------------------------------------------------\r\n";
    vector<Patient> ep; emergencyTree.getAll(ep);
    if (ep.empty()) ss << L"  (none)\r\n";
    for (auto& p : ep) {
        ss << (p.discharged?L"[DSCG] ":L"[EMGY] ")
           << L"ID:" << p.id
           << L"  " << wstring(p.name.begin(),p.name.end())
           << L"  Age:" << p.age
           << L"  Dx:" << wstring(p.disease.begin(),p.disease.end())
           << L"  Room:" << (p.roomNo>0?to_wstring(p.roomNo):wstring(L"N/A"))
           << L"  DocID:" << (p.doctorId>0?to_wstring(p.doctorId):wstring(L"N/A"))
           << L"\r\n";
    }
    ss << L"\r\n>>> NORMAL PATIENTS  [BST - O(log n) average] <<<\r\n";
    ss << L"----------------------------------------------------------\r\n";
    vector<Patient> np; normalTree.getAll(np);
    if (np.empty()) ss << L"  (none)\r\n";
    for (auto& p : np) {
        ss << (p.discharged?L"[DSCG] ":L"[NORM] ")
           << L"ID:" << p.id
           << L"  " << wstring(p.name.begin(),p.name.end())
           << L"  Age:" << p.age
           << L"  Dx:" << wstring(p.disease.begin(),p.disease.end())
           << L"  Room:" << (p.roomNo>0?to_wstring(p.roomNo):wstring(L"N/A"))
           << L"  DocID:" << (p.doctorId>0?to_wstring(p.doctorId):wstring(L"N/A"))
           << L"\r\n";
    }
    SetWindowTextW(hOutputBox, ss.str().c_str());
}

void SearchPatient(HWND hwnd) {
    wchar_t idW[50]={};
    GetWindowTextW(hEdit1, idW, 50);
    int id = safeWtoi(idW, 0);
    if (id<=0) { MessageBoxW(hwnd, L"Enter a valid numeric ID.", L"Input Error", MB_OK|MB_ICONWARNING); return; }
    Patient* p = FindPatientByID(id);
    wstringstream ss;
    if (!p) {
        ss << L"Patient ID " << id << L" not found.\r\nSearched BST + AVL Tree in O(log n) each.";
    } else {
        wstring wn(p->name.begin(),p->name.end()), wd(p->disease.begin(),p->disease.end()), wt(p->type.begin(),p->type.end());
        ss << L"FOUND  [" << (p->type=="Emergency"?L"AVL Tree":L"BST") << L" - O(log n)]\r\n";
        ss << L"======================================\r\n";
        ss << L"ID         : " << p->id   << L"\r\n";
        ss << L"Name       : " << wn      << L"\r\n";
        ss << L"Age        : " << p->age  << L"\r\n";
        ss << L"Disease    : " << wd      << L"\r\n";
        ss << L"Type       : " << wt      << L"\r\n";
        ss << L"Room       : " << (p->roomNo>0?to_wstring(p->roomNo):wstring(L"Not Assigned")) << L"\r\n";
        ss << L"Doctor ID  : " << (p->doctorId>0?to_wstring(p->doctorId):wstring(L"Not Assigned")) << L"\r\n";
        ss << L"Admitted   : " << wstring(p->admitDate.begin(),p->admitDate.end()) << L"\r\n";
        ss << L"Status     : " << (p->discharged?L"Discharged":L"Active") << L"\r\n";
    }
    if (hOutputBox) SetWindowTextW(hOutputBox, ss.str().c_str());
}

void SearchByName(HWND hwnd) {
    wchar_t nW[100]={};
    GetWindowTextW(hEdit1, nW, 100);
    wstring ws(nW); string nm(ws.begin(), ws.end());
    if (nm.empty()) { MessageBoxW(hwnd, L"Enter a name to search.", L"Input Error", MB_OK|MB_ICONWARNING); return; }
    vector<Patient> res;
    normalTree.searchByName(nm, res);
    emergencyTree.searchByName(nm, res);
    wstringstream ss;
    ss << L"Search results for name containing: \"" << ws << L"\"\r\n";
    ss << L"Found " << res.size() << L" patient(s).\r\n\r\n";
    for (auto& p : res)
        ss << L"ID:" << p.id << L"  " << wstring(p.name.begin(),p.name.end())
           << L"  Age:" << p.age << L"  [" << wstring(p.type.begin(),p.type.end()) << L"]\r\n";
    if (hOutputBox) SetWindowTextW(hOutputBox, ss.str().c_str());
}

void SearchByDisease(HWND hwnd) {
    wchar_t dW[100]={};
    GetWindowTextW(hEdit1, dW, 100);
    wstring ws(dW); string dis(ws.begin(), ws.end());
    if (dis.empty()) { MessageBoxW(hwnd, L"Enter a disease to search.", L"Input Error", MB_OK|MB_ICONWARNING); return; }
    vector<Patient> res;
    normalTree.searchByDisease(dis, res);
    emergencyTree.searchByDisease(dis, res);
    wstringstream ss;
    ss << L"Search results for disease containing: \"" << ws << L"\"\r\n";
    ss << L"Found " << res.size() << L" patient(s).\r\n\r\n";
    for (auto& p : res)
        ss << L"ID:" << p.id << L"  " << wstring(p.name.begin(),p.name.end())
           << L"  Dx:" << wstring(p.disease.begin(),p.disease.end())
           << L"  [" << wstring(p.type.begin(),p.type.end()) << L"]\r\n";
    if (hOutputBox) SetWindowTextW(hOutputBox, ss.str().c_str());
}

void DeletePatient(HWND hwnd) {
    wchar_t idW[50]={};
    GetWindowTextW(hEdit1, idW, 50);
    int id = safeWtoi(idW, 0);
    if (id<=0) { MessageBoxW(hwnd, L"Enter a valid numeric ID.", L"Input Error", MB_OK|MB_ICONWARNING); return; }
    Patient* ep = emergencyTree.search(id);
    Patient* np = normalTree.search(id);
    if (!ep && !np) { MessageBoxW(hwnd, L"Patient not found.", L"Not Found", MB_OK|MB_ICONERROR); return; }
    if (MessageBoxW(hwnd, L"Delete this patient permanently?\n\nUse Undo (sidebar) to restore.", L"Confirm Delete", MB_YESNO|MB_ICONQUESTION)!=IDYES) return;

    Patient* p = ep ? ep : np;
    Operation op; op.type="DELETE_PATIENT"; op.patient=*p;
    op.description = "Deleted patient ID:" + to_string(id);
    undoStack.push(op);

    if (ep) emergencyTree.remove(id);
    else    normalTree.remove(id);
    SavePatientsToFile();
    MessageBoxW(hwnd, L"Patient deleted. (O(log n) removal)\r\nPress Undo in sidebar to restore.", L"Deleted", MB_OK);
}

void DischargePatient(HWND hwnd) {
    wchar_t idW[50]={};
    GetWindowTextW(hEdit1, idW, 50);
    int id = safeWtoi(idW, 0);
    if (id<=0) { MessageBoxW(hwnd, L"Enter a valid numeric ID.", L"Input Error", MB_OK|MB_ICONWARNING); return; }
    Patient* p = FindPatientByID(id);
    if (!p) { MessageBoxW(hwnd, L"Patient not found.", L"Not Found", MB_OK|MB_ICONERROR); return; }
    if (p->discharged) { MessageBoxW(hwnd, L"Patient is already discharged.", L"Info", MB_OK); return; }

    Operation op; op.type="DISCHARGE"; op.patient=*p;
    op.description = "Discharged patient ID:" + to_string(id);
    undoStack.push(op);

    if (p->type=="Emergency") emergencyTree.setDischarged(id);
    else normalTree.setDischarged(id);
    if (p->roomNo > 0) {
        for (auto& r : rooms) if (r.roomNo==p->roomNo) { r.occupied=false; r.patientId=0; break; }
        SaveRoomsToFile();
    }
    SavePatientsToFile();
    MessageBoxW(hwnd, L"Patient discharged successfully.\r\nRoom freed (if assigned).", L"Discharged", MB_OK|MB_ICONINFORMATION);
}

void UndoLastOperation(HWND hwnd) {
    if (undoStack.empty()) { MessageBoxW(hwnd, L"Nothing to undo.", L"Undo", MB_OK|MB_ICONINFORMATION); return; }
    Operation op = undoStack.top(); undoStack.pop();
    wstring msg = L"Undoing: " + wstring(op.description.begin(), op.description.end());

    if (op.type=="ADD_PATIENT") {
        if (op.patient.type=="Emergency") emergencyTree.remove(op.patient.id);
        else normalTree.remove(op.patient.id);
        SavePatientsToFile(); msg += L"\n\nPatient removed from tree.";
    } else if (op.type=="DELETE_PATIENT") {
        if (op.patient.type=="Emergency") emergencyTree.insert(op.patient);
        else normalTree.insert(op.patient);
        SavePatientsToFile(); msg += L"\n\nPatient restored to tree.";
    } else if (op.type=="EDIT_PATIENT") {
        if (op.patient.type=="Emergency") emergencyTree.updatePatient(op.patient.id, op.patient);
        else normalTree.updatePatient(op.patient.id, op.patient);
        SavePatientsToFile(); msg += L"\n\nPatient restored to previous state.";
    } else if (op.type=="DISCHARGE") {
        Patient* p = FindPatientByID(op.patient.id);
        if (p) { p->discharged = false; SavePatientsToFile(); }
        msg += L"\n\nDischarge reversed.";
    } else if (op.type=="ADD_DOCTOR") {
        if (!doctors.empty() && doctors.back().id == op.extraInt) doctors.pop_back();
        SaveDoctorsToFile(); msg += L"\n\nDoctor removed.";
    }
    MessageBoxW(hwnd, msg.c_str(), L"Undo Complete", MB_OK|MB_ICONINFORMATION);
}

void AddDoctor(HWND hwnd) {
    wchar_t nW[100]={}, sW[100]={};
    GetWindowTextW(hEdit1, nW, 100);
    GetWindowTextW(hEdit2, sW, 100);
    wstring wsN(nW), wsS(sW);
    string name(wsN.begin(),wsN.end()), spec(wsS.begin(),wsS.end());
    if (name.empty()) { MessageBoxW(hwnd, L"Doctor name required.", L"Validation", MB_OK|MB_ICONWARNING); return; }
    int id = nextDoctorID++;
    doctors.push_back(Doctor(id, name, spec));
    SaveDoctorsToFile();
    Operation op; op.type="ADD_DOCTOR"; op.extraInt=id;
    op.description = "Added doctor " + name + " (ID:" + to_string(id) + ")";
    undoStack.push(op);
    MessageBoxW(hwnd, (L"Doctor Added!\nID: " + to_wstring(id) + L"\nName: " + wsN).c_str(), L"Success", MB_OK|MB_ICONINFORMATION);
}

void ShowDoctors(HWND hwnd) {
    if (!hOutputBox) CreateOutputBox(hwnd);
    wstringstream ss;
    ss << L"========== DOCTORS (" << doctors.size() << L" total) ==========\r\n\r\n";
    if (doctors.empty()) ss << L"No doctors on record.\r\n";
    for (auto& d : doctors) {
        ss << L"ID: " << d.id
           << L"   Name: " << wstring(d.name.begin(),d.name.end())
           << L"   Specialization: " << wstring(d.specialization.begin(),d.specialization.end())
           << L"   Status: " << (d.available?L"Available":L"Busy") << L"\r\n";
        ss << L"----------------------------------------------------------\r\n";
    }
    SetWindowTextW(hOutputBox, ss.str().c_str());
}

void AssignDoctor(HWND hwnd) {
    wchar_t pidW[50]={}, didW[50]={};
    GetWindowTextW(hEdit1, pidW, 50);
    GetWindowTextW(hEdit2, didW, 50);
    int pid = safeWtoi(pidW, 0), did = safeWtoi(didW, 0);
    if (pid<=0||did<=0) { MessageBoxW(hwnd, L"Enter valid Patient ID and Doctor ID.", L"Input Error", MB_OK|MB_ICONWARNING); return; }
    Patient* p = FindPatientByID(pid);
    if (!p) { MessageBoxW(hwnd, L"Patient not found.", L"Error", MB_OK|MB_ICONERROR); return; }
    Doctor* doc = nullptr;
    for (auto& d : doctors) if (d.id==did) { doc=&d; break; }
    if (!doc) { MessageBoxW(hwnd, L"Doctor not found.", L"Error", MB_OK|MB_ICONERROR); return; }
    if (p->type=="Emergency") emergencyTree.updateDoctor(pid, did);
    else normalTree.updateDoctor(pid, did);
    SavePatientsToFile();
    wstring msg = L"Doctor " + wstring(doc->name.begin(),doc->name.end()) +
                  L" (ID:" + to_wstring(did) + L") assigned to patient " +
                  wstring(p->name.begin(),p->name.end()) + L" (ID:" + to_wstring(pid) + L")";
    if (hOutputBox) SetWindowTextW(hOutputBox, msg.c_str());
    MessageBoxW(hwnd, msg.c_str(), L"Assigned", MB_OK|MB_ICONINFORMATION);
}

void GenerateBill(HWND hwnd) {
    wchar_t idW[50]={};
    GetWindowTextW(hEdit1, idW, 50);
    int id = safeWtoi(idW, 0);
    if (id<=0) { MessageBoxW(hwnd, L"Enter valid Patient ID.", L"Input Error", MB_OK|MB_ICONWARNING); return; }
    Patient* p = FindPatientByID(id);
    if (!p) { MessageBoxW(hwnd, L"Patient not found.", L"Error", MB_OK|MB_ICONERROR); return; }

    bool isEmg = (p->type=="Emergency");
    int roomC  = isEmg ? 8000 : 5000;
    int docFee = isEmg ? 5000 : 3000;
    int medFee = isEmg ? 4000 : 2000;
    int total  = roomC + docFee + medFee;

    BillNode* bn = new BillNode();
    bn->patientId=id; bn->patientName=p->name; bn->patientType=p->type;
    bn->roomCharges=roomC; bn->doctorFee=docFee; bn->medicineFee=medFee;
    bn->total=total; bn->date=GetDateString();
    billList.push(bn);
    SaveBillsToFile();

    wstring wname(p->name.begin(),p->name.end()), wtype(p->type.begin(),p->type.end());
    wstringstream ss;
    ss << L"========== HOSPITAL BILL ==========\r\n\r\n";
    ss << L"Patient Name  : " << wname  << L"\r\n";
    ss << L"Patient ID    : " << p->id  << L"\r\n";
    ss << L"Type          : " << wtype  << L"\r\n";
    ss << L"Date          : " << wstring(bn->date.begin(),bn->date.end()) << L"\r\n\r\n";
    ss << L"Room Charges  : Rs. " << roomC  << L"\r\n";
    ss << L"Doctor Fee    : Rs. " << docFee << L"\r\n";
    ss << L"Medicine Fee  : Rs. " << medFee << L"\r\n";
    ss << L"------------------------------------\r\n";
    ss << L"TOTAL         = Rs. " << total  << L"\r\n\r\n";
    ss << (isEmg ? L"(Emergency surcharge applied)\r\n" : L"(Standard rates applied)\r\n");
    ss << L"\r\n[Fetched from " << (isEmg?L"AVL Tree":L"BST") << L" in O(log n)]\r\n";
    ss << L"[Stored in Linked List - O(1) insertion]\r\n";
    if (hOutputBox) SetWindowTextW(hOutputBox, ss.str().c_str());

    ofstream f("bill_" + to_string(id) + "_" + GetDateString() + ".txt");
    if (f) {
        f << "=== HOSPITAL BILL ===\n"
          << "Patient: " << p->name << " (ID:" << id << ")\n"
          << "Type: " << p->type << "\nDate: " << bn->date << "\n\n"
          << "Room: Rs." << roomC << "\nDoctor: Rs." << docFee
          << "\nMedicine: Rs." << medFee << "\n---------\nTotal: Rs." << total << "\n";
    }
    MessageBoxW(hwnd, (L"Bill generated!\nTotal: Rs. " + to_wstring(total)).c_str(), L"Bill", MB_OK);
}

void ShowAllBills(HWND hwnd) {
    if (!hOutputBox) CreateOutputBox(hwnd);
    wstringstream ss;
    ss << L"========== BILL HISTORY (Linked List - newest first) ==========\r\n\r\n";
    BillNode* n = billList.getHead(); int cnt = 0;
    while (n) {
        cnt++;
        ss << L"#" << cnt << L"  PatID:" << n->patientId
           << L"  " << wstring(n->patientName.begin(),n->patientName.end())
           << L"  [" << wstring(n->patientType.begin(),n->patientType.end()) << L"]"
           << L"  Total: Rs." << n->total
           << L"  Date: " << wstring(n->date.begin(),n->date.end()) << L"\r\n";
        n = n->next;
    }
    if (cnt==0) ss << L"No bills generated yet.\r\n";
    SetWindowTextW(hOutputBox, ss.str().c_str());
}

void AssignRoom(HWND hwnd) {
    wchar_t idW[50]={};
    GetWindowTextW(hEdit1, idW, 50);
    int id = safeWtoi(idW, 0);
    if (id<=0) { MessageBoxW(hwnd, L"Enter valid Patient ID.", L"Input Error", MB_OK|MB_ICONWARNING); return; }
    Patient* p = FindPatientByID(id);
    if (!p) { MessageBoxW(hwnd, L"Patient not found.", L"Error", MB_OK|MB_ICONERROR); return; }
    if (p->discharged) { MessageBoxW(hwnd, L"Cannot assign room to discharged patient.", L"Error", MB_OK|MB_ICONWARNING); return; }
    if (p->roomNo > 0) {
        MessageBoxW(hwnd, (L"Room already assigned: " + to_wstring(p->roomNo)).c_str(), L"Info", MB_OK);
        return;
    }

    bool isEmg = (p->type=="Emergency");
    int roomNo = 0;
    for (auto& r : rooms) {
        if (!r.occupied && ((isEmg && r.wing=="Emergency") || (!isEmg && r.wing=="General"))) {
            roomNo = r.roomNo; r.occupied=true; r.patientId=id; break;
        }
    }
    if (roomNo==0) {
        roomNo = isEmg ? nextEmergencyRoom++ : nextNormalRoom++;
        if (isEmg && roomNo>299) roomNo=299;
        if (!isEmg && roomNo>199) roomNo=199;
    }

    if (isEmg) emergencyTree.updateRoom(id, roomNo);
    else       normalTree.updateRoom(id, roomNo);
    SavePatientsToFile(); SaveRoomsToFile();

    wstring wname(p->name.begin(),p->name.end()), wtype(p->type.begin(),p->type.end());
    wstringstream ss;
    ss << L"Room Assigned!\r\n\r\n";
    ss << L"Patient  : " << wname << L"\r\n";
    ss << L"Type     : " << wtype << L"\r\n";
    ss << L"Room No  : " << roomNo << L"\r\n";
    ss << (isEmg ? L"Wing     : Emergency Wing (Floor 2)\r\n" : L"Wing     : General Ward (Floor 1)\r\n");
    ss << L"\r\n[Updated in " << (isEmg?L"AVL Tree":L"BST") << L" - O(log n)]";
    if (hOutputBox) SetWindowTextW(hOutputBox, ss.str().c_str());
    MessageBoxW(hwnd, ss.str().c_str(), L"Room Assigned", MB_OK|MB_ICONINFORMATION);
}

void ShowAllRooms(HWND hwnd) {
    if (!hOutputBox) CreateOutputBox(hwnd);
    wstringstream ss;
    ss << L"========== ROOM STATUS ==========\r\n\r\n";
    ss << L"GENERAL WARD (101-130):\r\n";
    for (auto& r : rooms)
        if (r.wing=="General")
            ss << L"  Room " << r.roomNo << L": "
               << (r.occupied?L"OCCUPIED (PID:"+to_wstring(r.patientId)+L")":L"Vacant") << L"\r\n";
    ss << L"\r\nEMERGENCY WING (201-220):\r\n";
    for (auto& r : rooms)
        if (r.wing=="Emergency")
            ss << L"  Room " << r.roomNo << L": "
               << (r.occupied?L"OCCUPIED (PID:"+to_wstring(r.patientId)+L")":L"Vacant") << L"\r\n";
    SetWindowTextW(hOutputBox, ss.str().c_str());
}

void EnqueuePatient(HWND hwnd) {
    wchar_t nW[100]={}, rW[100]={};
    GetWindowTextW(hEdit1, nW, 100);
    GetWindowTextW(hEdit2, rW, 100);
    wstring wsN(nW), wsR(rW);
    string name(wsN.begin(),wsN.end()), reason(wsR.begin(),wsR.end());
    if (name.empty()) { MessageBoxW(hwnd, L"Enter patient name.", L"Input Error", MB_OK|MB_ICONWARNING); return; }
    int prio = 3;
    if (hComboPrio) prio = (int)SendMessage(hComboPrio, CB_GETCURSEL, 0, 0) + 1;
    WaitingPatient wp; wp.name=name; wp.priority=prio; wp.reason=reason; wp.ticketNo=nextTicket++;
    waitingQueue.push(wp);
    const wchar_t* prioStr[] = { L"Critical", L"Urgent", L"Normal" };
    MessageBoxW(hwnd, (wstring(L"Added to queue!\nTicket #")+to_wstring(wp.ticketNo)+L"\nPriority: "+prioStr[prio-1]).c_str(), L"Queued", MB_OK|MB_ICONINFORMATION);
    UpdateStatus(hwnd);
}

void DequeuePatient(HWND hwnd) {
    if (waitingQueue.empty()) { MessageBoxW(hwnd, L"Waiting queue is empty.", L"Queue", MB_OK|MB_ICONINFORMATION); return; }
    WaitingPatient wp = waitingQueue.top(); waitingQueue.pop();
    wstring wsN(wp.name.begin(),wp.name.end()), wsR(wp.reason.begin(),wp.reason.end());
    const wchar_t* prioStr[] = { L"Critical", L"Urgent", L"Normal" };
    MessageBoxW(hwnd, (wstring(L"Next Patient (Priority Queue):\n\n")+
        L"Ticket  : #"+to_wstring(wp.ticketNo)+L"\nName    : "+wsN+
        L"\nPriority: "+prioStr[wp.priority-1]+L"\nReason  : "+wsR).c_str(), L"Dequeued", MB_OK);
    UpdateStatus(hwnd);
}

void ShowQueue(HWND hwnd) {
    if (!hOutputBox) CreateOutputBox(hwnd);
    wstringstream ss;
    ss << L"========== WAITING QUEUE (Critical > Urgent > Normal) ==========\r\n\r\n";
    auto qcopy = waitingQueue;
    int pos=1;
    const wchar_t* prioStr[] = { L"Critical", L"Urgent", L"Normal" };
    while (!qcopy.empty()) {
        WaitingPatient wp = qcopy.top(); qcopy.pop();
        wstring wsN(wp.name.begin(),wp.name.end()), wsR(wp.reason.begin(),wp.reason.end());
        ss << L"[" << pos++ << L"]  Ticket #" << wp.ticketNo
           << L"  |  " << wsN
           << L"  |  " << prioStr[wp.priority-1]
           << L"  |  " << wsR << L"\r\n";
    }
    if (pos==1) ss << L"Queue is empty.\r\n";
    SetWindowTextW(hOutputBox, ss.str().c_str());
}

// ========================= WINDOW PROCEDURE ==================================

LRESULT CALLBACK WindowProcedure(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        EnsureFonts();
        CreateSidebar(hwnd);
        hStatusBar = CreateWindowW(L"STATIC", L"",
            WS_VISIBLE|WS_CHILD|SS_LEFT,
            0, WIN_H-STATUS_H, WIN_W, STATUS_H,
            hwnd, NULL, NULL, NULL);
        if (hSubFont) SendMessage(hStatusBar, WM_SETFONT, (WPARAM)hSubFont, TRUE);
        UpdateStatus(hwnd);
        break;

    case WM_DRAWITEM: {
        LPDRAWITEMSTRUCT dis = (LPDRAWITEMSTRUCT)lp;
        if (dis->CtlType == ODT_BUTTON) StyleButton(dis);
        return TRUE;
    }

    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wp;
        HWND ctrl = (HWND)lp;
        if (ctrl == hStatusBar) {
            SetBkMode(hdc, OPAQUE);
            SetBkColor(hdc, CLR_STATUS_BG);
            SetTextColor(hdc, CLR_TEXT_SECONDARY);
            static HBRUSH sb = NULL;
            if (!sb) sb = CreateSolidBrush(CLR_STATUS_BG);
            return (LRESULT)sb;
        }
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, CLR_TEXT_SECONDARY);
        static HBRUSH ctlBr = NULL;
        if (!ctlBr) ctlBr = CreateSolidBrush(CLR_CONTENT_BG);
        return (LRESULT)ctlBr;
    }

    case WM_CTLCOLOREDIT: {
        HDC hdc = (HDC)wp;
        SetBkColor(hdc, CLR_INPUT_BG);
        SetTextColor(hdc, CLR_TEXT_PRIMARY);
        static HBRUSH eb = NULL;
        if (!eb) eb = CreateSolidBrush(CLR_INPUT_BG);
        return (LRESULT)eb;
    }

    case WM_CTLCOLORLISTBOX: {
        HDC hdc = (HDC)wp;
        SetBkColor(hdc, CLR_INPUT_BG);
        SetTextColor(hdc, CLR_TEXT_PRIMARY);
        static HBRUSH lb = NULL;
        if (!lb) lb = CreateSolidBrush(CLR_INPUT_BG);
        return (LRESULT)lb;
    }

    case WM_CTLCOLORBTN: {
        // Radio buttons need transparent bg
        HDC hdc = (HDC)wp;
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, CLR_TEXT_PRIMARY);
        static HBRUSH rbb = NULL;
        if (!rbb) rbb = CreateSolidBrush(CLR_CONTENT_BG);
        return (LRESULT)rbb;
    }

    case WM_COMMAND: {
        int prevScreen = currentScreen;
        switch (LOWORD(wp)) {
            case BTN_HOME:
                currentScreen=0; ClearControls(hwnd); break;
            case BTN_PATIENT:
                currentScreen=1; ClearControls(hwnd); CreatePatientMenu(hwnd); break;
            case BTN_DOCTOR:
                currentScreen=2; ClearControls(hwnd); CreateDoctorMenu(hwnd); break;
            case BTN_BILLING:
                currentScreen=3; CreateBillingForm(hwnd); break;
            case BTN_ROOM:
                currentScreen=4; CreateRoomForm(hwnd); break;
            case BTN_WAITING:
                currentScreen=5; CreateWaitingForm(hwnd); break;
            case BTN_UNDO:
                UndoLastOperation(hwnd); break;

            // Patient sub-menu actions
            case BTN_ADD_PATIENT:    CreatePatientForm(hwnd); break;
            case BTN_SHOW_PATIENT: {
                // Show all: clear form controls but keep toolbar; create output box
                // We destroy form controls only (not toolbar ones)
                if (hEdit1)    { DestroyWindow(hEdit1);    hEdit1=NULL; }
                if (hEdit2)    { DestroyWindow(hEdit2);    hEdit2=NULL; }
                if (hEdit3)    { DestroyWindow(hEdit3);    hEdit3=NULL; }
                if (hEdit4)    { DestroyWindow(hEdit4);    hEdit4=NULL; }
                for (int i=LBL_1;i<=LBL_6;i++){HWND h=GetDlgItem(hwnd,i);if(h)DestroyWindow(h);}
                if (hRdoNormal)    { DestroyWindow(hRdoNormal);    hRdoNormal=NULL; }
                if (hRdoEmergency) { DestroyWindow(hRdoEmergency); hRdoEmergency=NULL; }
                if (hOutputBox) { DestroyWindow(hOutputBox); hOutputBox=NULL; }
                // Create output box for patient list
                int outY = PAT_FORM_START_Y;
                int outH = WIN_H - STATUS_H - outY - 10;
                hOutputBox = CreateWindowW(L"EDIT", L"",
                    WS_VISIBLE|WS_CHILD|WS_VSCROLL|WS_HSCROLL|WS_BORDER|
                    ES_MULTILINE|ES_AUTOVSCROLL|ES_READONLY,
                    CONTENT_X+FORM_PAD, outY, CONTENT_W-FORM_PAD*2, outH,
                    hwnd, NULL, NULL, NULL);
                if (hOutFont) SendMessage(hOutputBox, WM_SETFONT, (WPARAM)hOutFont, TRUE);
                ShowAllPatients(hwnd);
                break;
            }
            case BTN_SEARCH_PATIENT: CreateSearchFormID(hwnd, L"Patient ID:", BTN_SEARCH_ID); break;
            case BTN_SEARCH_NAME:    CreateSearchFormID(hwnd, L"Name (partial OK):", BTN_DO_SEARCH_NAME); break;
            case BTN_SEARCH_DISEASE: CreateSearchFormID(hwnd, L"Disease (partial OK):", BTN_DO_SEARCH_DIS); break;
            case BTN_SEARCH_ID:      SearchPatient(hwnd); break;
            case BTN_DO_SEARCH_NAME: SearchByName(hwnd); break;
            case BTN_DO_SEARCH_DIS:  SearchByDisease(hwnd); break;

            case BTN_DELETE_PATIENT:
                CreateSearchFormID(hwnd, L"Patient ID to Delete:", BTN_CONFIRM_DELETE); break;
            case BTN_CONFIRM_DELETE:
                DeletePatient(hwnd); break;

            case BTN_DISCHARGE: {
                // Create search form with a DISCHARGE action button (id=97)
                CreateSearchFormID(hwnd, L"Patient ID to Discharge:", 97);
                break;
            }
            case 97: DischargePatient(hwnd); break;

            case BTN_EDIT_PATIENT: {
                CreateSearchFormID(hwnd, L"Patient ID to Edit:", 96);
                break;
            }
            case 96: {
                wchar_t idW[50]={}; GetWindowTextW(hEdit1, idW, 50);
                int id = safeWtoi(idW, 0);
                Patient* p = FindPatientByID(id);
                if (!p) { MessageBoxW(hwnd, L"Patient not found.", L"Error", MB_OK|MB_ICONERROR); break; }
                CreateEditForm(hwnd, p);
                break;
            }
            case BTN_SAVE_EDIT:
                EditPatient(hwnd);
                ClearControls(hwnd);
                CreatePatientMenu(hwnd);
                break;
            case BTN_SAVE_PATIENT:
                AddPatient(hwnd);
                ClearControls(hwnd);
                CreatePatientMenu(hwnd);
                break;

            // Doctor
            case BTN_ADD_DOCTOR:    CreateDoctorForm(hwnd); break;
            case BTN_SHOW_DOCTOR: {
                if (hEdit1){DestroyWindow(hEdit1);hEdit1=NULL;}
                if (hEdit2){DestroyWindow(hEdit2);hEdit2=NULL;}
                for(int i=LBL_1;i<=LBL_6;i++){HWND h=GetDlgItem(hwnd,i);if(h)DestroyWindow(h);}
                if(hOutputBox){DestroyWindow(hOutputBox);hOutputBox=NULL;}
                int outY = FORM_START_Y;
                int outH = WIN_H-STATUS_H-outY-10;
                hOutputBox = CreateWindowW(L"EDIT",L"",
                    WS_VISIBLE|WS_CHILD|WS_VSCROLL|WS_HSCROLL|WS_BORDER|
                    ES_MULTILINE|ES_AUTOVSCROLL|ES_READONLY,
                    CONTENT_X+FORM_PAD, outY, CONTENT_W-FORM_PAD*2, outH,
                    hwnd,NULL,NULL,NULL);
                if(hOutFont) SendMessage(hOutputBox,WM_SETFONT,(WPARAM)hOutFont,TRUE);
                ShowDoctors(hwnd);
                break;
            }
            case BTN_SAVE_DOCTOR:
                AddDoctor(hwnd);
                ClearControls(hwnd);
                CreateDoctorMenu(hwnd);
                break;
            case BTN_ASSIGN_DOCTOR: CreateAssignDoctorForm(hwnd); break;
            case BTN_DO_ASSIGN_DOC: AssignDoctor(hwnd); break;

            // Billing
            case BTN_GENERATE_BILL: GenerateBill(hwnd); break;
            case BTN_SHOW_BILLS:    ShowAllBills(hwnd); break;

            // Room
            case BTN_DO_ASSIGN_ROOM: AssignRoom(hwnd); break;
            case BTN_SHOW_ROOMS:     ShowAllRooms(hwnd); break;

            // Waiting queue
            case BTN_ENQUEUE:    EnqueuePatient(hwnd); break;
            case BTN_DEQUEUE:    DequeuePatient(hwnd); break;
            case BTN_SHOW_QUEUE: ShowQueue(hwnd); break;
        }
        if (currentScreen != prevScreen || LOWORD(wp)==BTN_UNDO)
            InvalidateRect(hwnd, NULL, TRUE);
        else
            InvalidateRect(hwnd, NULL, FALSE);
        UpdateStatus(hwnd);
        break;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        DrawContentBg(hdc, hwnd);
        DrawSidebarBg(hdc);
        DrawSidebarHeader(hdc);
        DrawStatusBar(hdc, hwnd);
        DrawContentHeader(hdc);
        if (currentScreen == 0) {
            DrawDashboard(hdc, hwnd);
        } else {
            // Draw toolbar background for non-home screens
            DrawToolbarBg(hdc);
        }
        EndPaint(hwnd, &ps);
        UpdateStatus(hwnd);
        break;
    }

    case WM_DESTROY:
        AutoBackup();
        if (hBtnFont)  { DeleteObject(hBtnFont);  hBtnFont  = NULL; }
        if (hLblFont)  { DeleteObject(hLblFont);  hLblFont  = NULL; }
        if (hHeadFont) { DeleteObject(hHeadFont); hHeadFont = NULL; }
        if (hSubFont)  { DeleteObject(hSubFont);  hSubFont  = NULL; }
        if (hCardFont) { DeleteObject(hCardFont); hCardFont = NULL; }
        if (hOutFont)  { DeleteObject(hOutFont);  hOutFont  = NULL; }
        if (hNavFont)  { DeleteObject(hNavFont);  hNavFont  = NULL; }
        if (hToolFont) { DeleteObject(hToolFont); hToolFont = NULL; }
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hwnd, msg, wp, lp);
    }
    return 0;
}

// ========================= WINMAIN ===========================================

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow) {
    LoadPatientsFromFile();
    LoadDoctorsFromFile();
    LoadBillsFromFile();
    LoadRoomsFromFile();

    WNDCLASSW wc     = {0};
    wc.lpfnWndProc   = WindowProcedure;
    wc.hInstance     = hInst;
    wc.lpszClassName = L"HospitalDSAv3";
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)CreateSolidBrush(CLR_CONTENT_BG);
    wc.style         = CS_HREDRAW | CS_VREDRAW;

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowW(
        L"HospitalDSAv3",
        L"Hospital Management System v3.0  \u2502  BST \u00B7 AVL \u00B7 Priority Queue \u00B7 Stack \u00B7 Linked List",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        50, 20, WIN_W, WIN_H,
        NULL, NULL, hInst, NULL);

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg = {0};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}
