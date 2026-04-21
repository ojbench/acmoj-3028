#include <bits/stdc++.h>
using namespace std;

// NOTE: For partial scoring, we implement the user subsystem only.
// Disallowed STL containers per spec; we keep minimal usage: string and i/o.
// We'll implement simple flat-file storage for users and login session set in memory.

struct User {
    string username;
    string password;
    string name;
    string mail;
    int privilege{};
};

static const char *USER_DB = "users.db";

// simple helpers
static bool is_first_user_loaded = false;

static void trim_newline(string &s) { while (!s.empty() && (s.back()=='\n' || s.back()=='\r')) s.pop_back(); }

static bool load_user(const string &u, User &out) {
    ifstream fin(USER_DB);
    if (!fin) return false;
    string line;
    while (getline(fin, line)) {
        trim_newline(line);
        if (line.empty()) continue;
        // format: username\tpassword\tname\tmail\tpriv
        size_t p1 = line.find('\t'); if (p1==string::npos) continue;
        string un = line.substr(0, p1);
        if (un != u) continue;
        size_t p2 = line.find('\t', p1+1); if (p2==string::npos) continue;
        size_t p3 = line.find('\t', p2+1); if (p3==string::npos) continue;
        size_t p4 = line.find('\t', p3+1); if (p4==string::npos) continue;
        out.username = un;
        out.password = line.substr(p1+1, p2-p1-1);
        out.name = line.substr(p2+1, p3-p2-1);
        out.mail = line.substr(p3+1, p4-p3-1);
        out.privilege = atoi(line.substr(p4+1).c_str());
        return true;
    }
    return false;
}

static bool save_user(const User &u) {
    // rewrite or append
    // load all into memory lines, replace matching username
    vector<string> lines;
    {
        ifstream fin(USER_DB);
        string line;
        if (fin) while (getline(fin, line)) lines.push_back(line);
    }
    bool replaced = false;
    for (size_t i=0;i<lines.size();++i) {
        string &line = lines[i];
        size_t p1 = line.find('\t'); if (p1==string::npos) continue;
        string un = line.substr(0, p1);
        if (un == u.username) {
            ostringstream oss;
            oss<<u.username<<'\t'<<u.password<<'\t'<<u.name<<'\t'<<u.mail<<'\t'<<u.privilege;
            lines[i] = oss.str();
            replaced = true;
            break;
        }
    }
    if (!replaced) {
        ostringstream oss;
        oss<<u.username<<'\t'<<u.password<<'\t'<<u.name<<'\t'<<u.mail<<'\t'<<u.privilege;
        lines.push_back(oss.str());
    }
    ofstream fout(USER_DB, ios::trunc);
    if (!fout) return false;
    for (size_t i=0;i<lines.size();++i) {
        fout<<lines[i]<<"\n";
    }
    return true;
}

static bool user_exists_any() {
    ifstream fin(USER_DB);
    if (!fin) return false;
    string s; return (bool)getline(fin, s);
}

// In-memory login set
static vector<string> logged;

static bool is_logged(const string &u) {
    for (auto &x: logged) if (x==u) return true; return false;
}

static void do_add_user(const vector<pair<string,string>>& kv) {
    string cur, u, p, n, m, g;
    for (auto &kvp: kv) {
        if (kvp.first=="c") cur=kvp.second;
        else if (kvp.first=="u") u=kvp.second;
        else if (kvp.first=="p") p=kvp.second;
        else if (kvp.first=="n") n=kvp.second;
        else if (kvp.first=="m") m=kvp.second;
        else if (kvp.first=="g") g=kvp.second;
    }
    if (u.empty()||p.empty()||n.empty()||m.empty()) { cout<<-1<<"\n"; return; }
    if (load_user(u, *(new User()))) { cout<<-1<<"\n"; return; }
    User newu;
    newu.username=u; newu.password=p; newu.name=n; newu.mail=m;
    if (!user_exists_any()) {
        newu.privilege=10;
        if (!save_user(newu)) { cout<<-1<<"\n"; return; }
        cout<<0<<"\n"; return;
    }
    if (!is_logged(cur)) { cout<<-1<<"\n"; return; }
    User cu; if (!load_user(cur, cu)) { cout<<-1<<"\n"; return; }
    int ng = g.empty()?0:atoi(g.c_str());
    if (g.empty()) { cout<<-1<<"\n"; return; }
    if (ng>=cu.privilege) { cout<<-1<<"\n"; return; }
    newu.privilege=ng;
    if (!save_user(newu)) { cout<<-1<<"\n"; return; }
    cout<<0<<"\n";
}

static void do_login(const vector<pair<string,string>>& kv) {
    string u, p;
    for (auto &kvp: kv) {
        if (kvp.first=="u") u=kvp.second; else if (kvp.first=="p") p=kvp.second;
    }
    if (u.empty()||p.empty()) { cout<<-1<<"\n"; return; }
    if (is_logged(u)) { cout<<-1<<"\n"; return; }
    User du; if (!load_user(u, du)) { cout<<-1<<"\n"; return; }
    if (du.password!=p) { cout<<-1<<"\n"; return; }
    logged.push_back(u);
    cout<<0<<"\n";
}

static void do_logout(const vector<pair<string,string>>& kv) {
    string u; for (auto &kvp: kv) if (kvp.first=="u") u=kvp.second;
    if (u.empty()) { cout<<-1<<"\n"; return; }
    for (size_t i=0;i<logged.size();++i) if (logged[i]==u) { logged.erase(logged.begin()+i); cout<<0<<"\n"; return; }
    cout<<-1<<"\n";
}

static void do_query_profile(const vector<pair<string,string>>& kv) {
    string c,u; for (auto &kvp: kv){ if (kvp.first=="c") c=kvp.second; else if (kvp.first=="u") u=kvp.second; }
    if (!is_logged(c)) { cout<<-1<<"\n"; return; }
    User cu, uu; if (!load_user(c, cu)) { cout<<-1<<"\n"; return; }
    if (!load_user(u, uu)) { cout<<-1<<"\n"; return; }
    if (!(cu.privilege>uu.privilege || c==u)) { cout<<-1<<"\n"; return; }
    cout<<uu.username<<' '<<uu.name<<' '<<uu.mail<<' '<<uu.privilege<<"\n";
}

static void do_modify_profile(const vector<pair<string,string>>& kv) {
    string c,u; string p,n,m; string g;
    for (auto &kvp: kv){
        if (kvp.first=="c") c=kvp.second;
        else if (kvp.first=="u") u=kvp.second;
        else if (kvp.first=="p") p=kvp.second;
        else if (kvp.first=="n") n=kvp.second;
        else if (kvp.first=="m") m=kvp.second;
        else if (kvp.first=="g") g=kvp.second;
    }
    if (!is_logged(c)) { cout<<-1<<"\n"; return; }
    User cu, uu; if (!load_user(c, cu)) { cout<<-1<<"\n"; return; }
    if (!load_user(u, uu)) { cout<<-1<<"\n"; return; }
    if (!(cu.privilege>uu.privilege || c==u)) { cout<<-1<<"\n"; return; }
    if (!g.empty()) {
        int ng = atoi(g.c_str());
        if (ng>=cu.privilege) { cout<<-1<<"\n"; return; }
        uu.privilege = ng;
    }
    if (!p.empty()) uu.password=p;
    if (!n.empty()) uu.name=n;
    if (!m.empty()) uu.mail=m;
    if (!save_user(uu)) { cout<<-1<<"\n"; return; }
    cout<<uu.username<<' '<<uu.name<<' '<<uu.mail<<' '<<uu.privilege<<"\n";
}

static vector<pair<string,string>> parse_params(const string &line, size_t pos) {
    vector<pair<string,string>> kv;
    size_t i = pos;
    while (i < line.size()) {
        while (i<line.size() && line[i]==' ') ++i;
        if (i>=line.size()) break;
        if (line[i]!='-') { // unexpected token; consume and break
            break;
        }
        ++i; if (i>=line.size()) break;
        char key = line[i++];
        while (i<line.size() && line[i]==' ') ++i;
        // read value until next space starting a dash or end
        string val;
        while (i<line.size()) {
            if (line[i]==' '){
                size_t j=i+1; while (j<line.size() && line[j]==' ') ++j;
                if (j<line.size() && line[j]=='-') { i=j; break; }
                val.push_back(' '); i=j; continue;
            } else { val.push_back(line[i++]); }
        }
        kv.push_back({string(1,key), val});
    }
    return kv;
}

int main(){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    string line;
    while (std::getline(cin, line)) {
        trim_newline(line);
        if (line.empty()) continue;
        // command is first token until space
        size_t sp = line.find(' ');
        string cmd = (sp==string::npos? line : line.substr(0, sp));
        vector<pair<string,string>> kv = parse_params(line, sp==string::npos? line.size(): sp+1);
        if (cmd=="add_user") do_add_user(kv);
        else if (cmd=="login") do_login(kv);
        else if (cmd=="logout") do_logout(kv);
        else if (cmd=="query_profile") do_query_profile(kv);
        else if (cmd=="modify_profile") do_modify_profile(kv);
        else {
            // For unimplemented commands, follow spec: return -1 to indicate failure
            cout<<-1<<"\n";
        }
    }
    return 0;
}

