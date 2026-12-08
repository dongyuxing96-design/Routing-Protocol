#include<bits/stdc++.h>
#include<windows.h>
#include<filesystem>
using namespace std;
#define endl '\n'
// _______________边优先队列_______________
struct HeapNode{
    int from;
    int to;
    int edgeId;
    long long dist; //存的是源点到to的距离 用于排序（用 long long，避免大权重相加溢出）
};
struct MinHeap{
    vector<HeapNode> data;
};

bool heapless(const HeapNode &a, const HeapNode &b){ //比较规则
    if(a.dist != b.dist) return a.dist < b.dist;
    if (a.to != b.to) return a.to < b.to;
    return a.edgeId < b.edgeId;
}

void heapSwap(MinHeap &h, int i, int j){
    HeapNode tmp = h.data[i];
    h.data[i] = h.data[j];
    h.data[j] = tmp;
}

void heapSiftUp(MinHeap &h, int i){ // 向上调整，插入的时候用
    while(i > 0){
        int pa = (i - 1) / 2;
        if(!heapless(h.data[i], h.data[pa])) break; //满足小根堆的条件
        heapSwap(h, i, pa); //不满足就交换
        i = pa;
    }
}

void heapSiftDown(MinHeap &h, int i){ //向下调整 弹出的时候用
    int n = (int)h.data.size();
    while(1){
        int left = i * 2 + 1;
        if(left >= n) break;
        int right = left + 1;
        int best = left;
        if(right < n && heapless(h.data[right], h.data[left])) best = right;
        if(!heapless(h.data[best], h.data[i])) break;
        heapSwap(h, i, best);
        i = best;
    }
}

void heapInit(MinHeap &h){ //初始化
    h.data.clear();
}

bool heapEmpty(const MinHeap &h){
    return h.data.empty();
}

void heapPush(MinHeap &h, const HeapNode& e){ //入队
    h.data.push_back(e);
    heapSiftUp(h, (int)h.data.size() - 1);
}

bool heapTop(const MinHeap &h, HeapNode& out){
    if(h.data.empty()) return false;
    out = h.data[0];
    return true;
}

bool heapPop(MinHeap &h, HeapNode& out){
    if(h.data.empty()) return false;
    out = h.data[0];
    int last = (int)h.data.size()-1;
    h.data[0] = h.data[last];
    h.data.pop_back();
    if(!h.data.empty()) heapSiftDown(h,0);
    return true;
}

// _______________图_______________
struct Node{
    string s;
    bool online; //是否参与最短路计算
    bool used;   //是否被删除
};

struct Edge{
    int u, v;
    int w;
    bool active; //是否参与最短路计算
    bool used;   //是否被删除
};

struct Graph{
    vector<Node> nodes;
    vector<Edge> edges;
    vector<vector<int>> adj; // 结点->边
};

int graphFindNode(const Graph &g, const string &name){ //按名字找结点，-1 表示没有
    for(int i = 0; i < (int)g.nodes.size(); i++){
        if(g.nodes[i].used && g.nodes[i].s == name) return i;
    }
    return -1;
}

int graphAddNode(Graph &g, const string &name){
    if(name.empty() || graphFindNode(g, name) >= 0) return -1; //重名直接拒绝，否则路径打印分不清
    int id = (int)g.nodes.size();
    g.nodes.push_back({name, true, true});
    g.adj.push_back({});
    return id;
}

int graphAddEdge(Graph &g, int u, int v, int w){ //有重边，边权不能为负
    int n = (int)g.nodes.size();
    if(u < 0 || u>= n || v < 0 || v >= n) return -1;
    if(u == v || w <= 0) return -1;
    if(!g.nodes[u].used || !g.nodes[v].used) return -1;
    int id = (int)g.edges.size();
    g.edges.push_back({u, v, w, true, true});
    g.adj[u].push_back(id);
    g.adj[v].push_back(id);
    return id;
}

bool graphDeleteEdge(Graph &g, int eid){ //逻辑删除：只置 used，ID 不复用
    if(eid < 0 || eid >= (int)g.edges.size()) return false;
    if(!g.edges[eid].used) return false; //已经删过了
    g.edges[eid].used = false;
    g.edges[eid].active = false;
    return true;
}

int graphDeleteNode(Graph &g, int nid){ //逻辑删除结点，顺带删掉挂在它上面的边；返回连带删除的边数，失败返回 -1
    if(nid < 0 || nid >= (int)g.nodes.size()) return -1;
    if(!g.nodes[nid].used) return -1;
    g.nodes[nid].used = false;
    g.nodes[nid].online = false;
    int cnt = 0;
    for(int eid : g.adj[nid]){
        if(g.edges[eid].used){
            g.edges[eid].used = false;
            g.edges[eid].active = false;
            cnt++;
        }
    }
    return cnt;
}

//_________________Dijkstra____________________

struct DijkstraResult{
    int source;
    vector<long long> dist; //源点到各点的距离（long long，防溢出）
    vector<int> prev; //最短路树的父结点
    vector<int> prevEdge; //最短路树的父边
    vector<bool> visited; //是否已经确定最短路
};

DijkstraResult dijkstra(const Graph &g, int source){
    int n = (int)g.nodes.size();
    DijkstraResult res;
    res.source = source;
    res.dist.assign(n, LLONG_MAX);
    res.prev.assign(n, -1);
    res.prevEdge.assign(n, -1);
    res.visited.assign(n, false);
    if(source < 0 || source >= n) return res;
    if(!g.nodes[source].online || !g.nodes[source].used) return res;

    res.dist[source] = 0;
    res.visited[source] = true;
    MinHeap pq;
    heapInit(pq);
    for(int eid : g.adj[source]){
        const Edge &e = g.edges[eid];
        if(!e.active || !e.used) continue;
        int to = (e.u == source ? e.v : e.u);
        if(!g.nodes[to].online || !g.nodes[to].used) continue;
        long long nd = e.w;
        if(nd < res.dist[to]){
            res.dist[to] = nd;
            res.prev[to] = source;
            res.prevEdge[to] = eid;
            heapPush(pq, {source, to, eid, nd});
        }
    }
    while(!heapEmpty(pq)){
        HeapNode cur;
        heapPop(pq, cur);
        int u = cur.to;
        if(cur.dist != res.dist[u]) continue;
        if(res.visited[u]) continue;
        res.visited[u] = true;
        for(int eid : g.adj[u]){
            const Edge &e = g.edges[eid];
            if(!e.active || !e.used) continue;
            int to = (e.u == u ? e.v : e.u);
            if(!g.nodes[to].online || !g.nodes[to].used) continue;
            long long nd = res.dist[u] + e.w;
            if(nd < res.dist[to]){
                res.dist[to] = nd;
                res.prev[to] = u;
                res.prevEdge[to] = eid;
                heapPush(pq,{u, to, eid, nd});
            }
        }
    }
    return res;
}

void printDijkstraResult(const DijkstraResult &res, const Graph &g){
    int n = (int)g.nodes.size();
    if(res.source < 0 || res.source >= n){
        cout << "源点ID 不存在。" << endl;
        return; //源点非法时不打印，避免越界
    }
    cout << "Source: " << g.nodes[res.source].s << endl;
    for(int i = 0; i < n; i++){
        if(i == res.source) continue;
        if(!g.nodes[i].used) continue;
        if(!g.nodes[i].online){
            cout << "To: " << g.nodes[i].s << " 离线中..." << endl;
            continue;
        }
        cout << "To: " << g.nodes[i].s << ", Distance: ";
        if(res.dist[i] == LLONG_MAX) cout << "∞";
        else cout << res.dist[i];
        cout << ", Path: ";
        if(res.dist[i] == LLONG_MAX) cout << "N/A";
        else{
            vector<int> path;
            for(int v = i; v != -1; v = res.prev[v]){
                path.push_back(v);
            }
            reverse(path.begin(), path.end());
            for(size_t j = 0; j < path.size(); j++){
                cout << g.nodes[path[j]].s;
                if(j + 1 < path.size()) cout << " -> ";
            }
        }
        cout << endl;
    }
}

void clearScreen(){ //API清屏
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if(hOut == INVALID_HANDLE_VALUE || !GetConsoleScreenBufferInfo(hOut, &csbi)) return;
    DWORD cells = (DWORD)csbi.dwSize.X * (DWORD)csbi.dwSize.Y;
    DWORD written = 0;
    COORD home = {0, 0};
    FillConsoleOutputCharacterA(hOut, ' ', cells, home, &written);
    FillConsoleOutputAttribute(hOut, csbi.wAttributes, cells, home, &written);
    SetConsoleCursorPosition(hOut, home);
}

void showMenu(){
    cout << "=== 菜单 ===" << endl;
    cout << "1. 添加结点" << endl;
    cout << "2. 添加边" << endl;
    cout << "3. 列出所有边" << endl;
    cout << "4. 列出所有结点" << endl;
    cout << "5. 运行 Dijkstra 求最短路径" << endl;
    cout << "6. 关闭一条边（模拟故障）" << endl;
    cout << "7. 打开一条边（恢复）" << endl;
    cout << "8. 关闭一个结点（模拟故障）" << endl;
    cout << "9. 打开一个结点（恢复）" << endl;
    cout << "10. 删除一条边" << endl;
    cout << "11. 删除一个结点（连同相关边）" << endl;
    cout << "12. 批量导入结点和边（从文件）" << endl;
    cout << "13. 退出" << endl;
}

void listNode(const Graph &g){
    cout << "=== 结点列表 ===" << endl;
    for(int i = 0; i <(int)g.nodes.size(); i++){
        const Node &node = g.nodes[i];
        if(!node.used){
            cout << "ID: " << i << ", Name: " << node.s << ", 已删除" << endl;
            continue;
        }
        cout << "ID: " << i << ", Name: " << node.s << ", Online: " << (node.online ? "Yes" : "No") << ", Used: " << (node.used ? "Yes" : "No") << endl;
    }
}

// std::ifstream 的窄字符串路径在 Windows 上按系统 ANSI(GBK) 解释，
// 而控制台输入是 UTF-8，直接传中文路径会打不开，所以先转宽字符
wstring pathToWide(const string &p){
    int len = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, p.c_str(), -1, nullptr, 0);
    UINT cp = CP_UTF8;
    DWORD flags = MB_ERR_INVALID_CHARS;
    if(len <= 0){ // 不是合法 UTF-8，再按系统 ANSI 解一次
        cp = CP_ACP;
        flags = 0;
        len = MultiByteToWideChar(cp, flags, p.c_str(), -1, nullptr, 0);
    }
    if(len <= 0) return L"";
    wstring w(len, L'\0');
    MultiByteToWideChar(cp, flags, p.c_str(), -1, &w[0], len);
    w.resize(len - 1); // 去掉结尾的 '\0'
    return w;
}

// 批量导入：第 1 行 "结点数 边数"，接着 n 行结点名，再 m 行 "起点 终点 权重"
// 起点/终点写的是本次导入内的 0 起始下标，方便一块一块导入
bool importFromFile(Graph &g, const string &path){
    ifstream fin;
    fin.open(filesystem::path(pathToWide(path)));
    if(!fin.is_open()) return false;

    // 记事本存 UTF-8 会在文件开头加 BOM，留着的话第一行数字解析不出来
    char bom[3] = {0, 0, 0};
    fin.read(bom, 3);
    if(!((unsigned char)bom[0] == 0xEF && (unsigned char)bom[1] == 0xBB && (unsigned char)bom[2] == 0xBF)){
        fin.clear();
        fin.seekg(0);
    }

    int n = 0, m = 0;
    if(!(fin >> n >> m)){
        cout << "文件格式错误：第一行应该是 \"结点数 边数\"。" << endl;
        return true;
    }
    if(n < 0 || m < 0){
        cout << "文件格式错误：结点数和边数不能是负数。" << endl;
        return true;
    }

    vector<int> id(n, -1); // 文件里的下标 -> 图里的结点ID；-1 表示这个结点没加进去
    int nodeOk = 0, nodeBad = 0;
    for(int i = 0; i < n; i++){
        string name;
        if(!(fin >> name)){
            cout << "文件提前结束：只读到 " << i << " 个结点名。" << endl;
            return true;
        }
        id[i] = graphAddNode(g, name);
        if(id[i] >= 0) nodeOk++;
        else nodeBad++;
    }

    int edgeOk = 0, edgeBad = 0;
    for(int i = 0; i < m; i++){
        int u = -1, v = -1, w = 0;
        if(!(fin >> u >> v >> w)){
            cout << "文件提前结束：只读到 " << i << " 条边。" << endl;
            break;
        }
        bool idxOk = (0 <= u && u < n && 0 <= v && v < n);
        if(!idxOk || id[u] < 0 || id[v] < 0 || graphAddEdge(g, id[u], id[v], w) < 0) edgeBad++;
        else edgeOk++;
    }

    cout << "导入完成：新增结点 " << nodeOk << " 个";
    if(nodeBad) cout << "（跳过重名或非法 " << nodeBad << " 个）";
    cout << "，新增边 " << edgeOk << " 条";
    if(edgeBad) cout << "（跳过非法 " << edgeBad << " 条）";
    cout << "。" << endl;
    return true;
}

void listEdge(const Graph &g){
    cout << "=== 边列表 ===" << endl;
    for(int i = 0; i < (int)g.edges.size(); i++){
        const Edge &edge = g.edges[i];
        if(!edge.used){
            cout << "ID: " << i << ", From: " << g.nodes[edge.u].s << ", To: " << g.nodes[edge.v].s << ", Weight: " << edge.w << ", 已删除" << endl;
            continue;
        }
        cout << "ID: " << i << ", From: " << g.nodes[edge.u].s << ", To: " << g.nodes[edge.v].s << ", Weight: " << edge.w << ", Active: " << (edge.active ? "Yes" : "No") << ", Used: " << (edge.used ? "Yes" : "No") << endl;
    }
}

int main(){
    SetConsoleOutputCP(CP_UTF8); // 输出：中文按 UTF-8 写进控制台
    SetConsoleCP(CP_UTF8);       // 输入：中文按 UTF-8 读进来
    ios::sync_with_stdio(false);

    Graph g;
    int op;
    while(true){
        showMenu();
        cout << "请选择操作：" << endl;
        cin >> op;
        switch(op){
            case 1:{ //添加结点
                string name;
                cout << "请输入结点名称（不含空格）：" << endl;
                cin >> name;
                int id = graphAddNode(g, name);
                if(id >= 0) cout << "结点 \"" << name << "\" 添加成功, ID: " << id << endl;
                else cout << "结点添加失败：名字为空或重名。" << endl;
                break;
            };
            case 2:{ //添加边
                int u,v,w;
                cout << "请输入边的起始ID、终止ID和权重(空格分隔):" << endl;
                if(!(cin >> u >> v >> w)){
                    cout << "输入无效：ID 和权重必须是整数。" << endl;
                    break;
                }
                int id = graphAddEdge(g, u, v, w);
                if(id >= 0) cout << "边添加成功,ID: " << id << endl;
                else cout << "边添加失败。" << endl;
                break;
            };
            case 3:{ //列出所有边
                listEdge(g);
                break;
            };
            case 4:{ //列出所有结点
                listNode(g);
                break;
            };
            case 5:{ //运行 Dijkstra 求最短路径
                if (g.nodes.empty()) {
                    cout << "图里还没有结点，先加结点。" << endl;
                    break;
                }
                int source;
                cout << "请输入源结点ID: " << endl;
                if(!(cin >> source)){
                    cout << "输入无效：源结点ID必须是整数。" << endl;
                    break;
                }
                if (source < 0 || source >= (int)g.nodes.size()){
                    cout << "结点ID 不存在。" << endl;
                    break;
                }
                if(!g.nodes[source].online || !g.nodes[source].used){
                    cout << "结点ID 不在线或已删除。" << endl;
                    break;
                }
                DijkstraResult result = dijkstra(g, source);
                printDijkstraResult(result, g);
                break;
            };
            case 6:{ //关闭一条边（模拟故障）
                int eid;
                cout << "请输入要关闭的边ID: " << endl;
                if(!(cin >> eid)){
                    cout << "输入无效：边ID必须是整数。" << endl;
                    break;
                }
                if(eid >= 0 && eid < (int)g.edges.size() && g.edges[eid].used){
                    g.edges[eid].active = false;
                    cout << "边ID: " << eid << " 已关闭。" << endl;
                } else {
                    cout << "无效的边ID。" << endl;
                }
                break;
            };
            case 7:{ //打开一条边（恢复）
                int eid;
                cout << "请输入你要打开的边ID: " << endl;
                if(!(cin >> eid)){
                    cout << "输入无效：边ID必须是整数。" << endl;
                    break;
                }
                if(eid >= 0 && eid < (int)g.edges.size() && g.edges[eid].used){
                    g.edges[eid].active = true;
                    cout << "边ID: " << eid << " 已打开。" << endl;
                }else{
                    cout << "无效的边ID。" << endl;
                }
                break;
            };
            case 8:{ //关闭一个结点（模拟故障）
                int nid;
                cout << "请输入要关闭的结点ID: " << endl;
                if(!(cin >> nid)){
                    cout << "输入无效：结点ID必须是整数。" << endl;
                    break;
                }
                if(nid >= 0 && nid <(int)g.nodes.size() && g.nodes[nid].used){
                    g.nodes[nid].online = false;
                    cout << "结点ID: " << nid << " 已关闭。" << endl;
                }else{
                    cout << "无效的结点ID。" << endl;
                }
                break;
            };
            case 9:{ //打开一个结点（恢复）
                int nid;
                cout << "请输入要打开的结点ID: " << endl;
                if(!(cin >> nid)){
                    cout << "输入无效：结点ID必须是整数。" << endl;
                    break;
                }
                if(nid >= 0 && nid <(int)g.nodes.size() && g.nodes[nid].used){
                    g.nodes[nid].online = true;
                    cout << "结点ID: " << nid << " 已打开。" << endl;
                }else{
                    cout << "无效的结点ID。" << endl;
                }
                break;
            };
            case 10:{ //删除一条边（逻辑删除）
                int eid;
                cout << "请输入要删除的边ID: " << endl;
                if(!(cin >> eid)){
                    cout << "输入无效：边ID必须是整数。" << endl;
                    break;
                }
                if(graphDeleteEdge(g, eid)){
                    cout << "边ID: " << eid << " 已删除（只做标记，ID 不会被重新分配）。" << endl;
                }else{
                    cout << "无效的边ID（不存在或已删除）。" << endl;
                }
                break;
            };
            case 11:{ //删除一个结点（逻辑删除，连带相关边）
                int nid;
                cout << "请输入要删除的结点ID: " << endl;
                if(!(cin >> nid)){
                    cout << "输入无效：结点ID必须是整数。" << endl;
                    break;
                }
                int cnt = graphDeleteNode(g, nid);
                if(cnt >= 0){
                    cout << "结点ID: " << nid << " 已删除（只做标记，ID 不会被重新分配）";
                    if(cnt > 0) cout << "，同时删除了 " << cnt << " 条相关边";
                    cout << "。" << endl;
                }else{
                    cout << "无效的结点ID（不存在或已删除）。" << endl;
                }
                break;
            };
            case 12:{ //从文件批量导入结点和边
                string path;
                cout << "文件格式：" << endl;
                cout << "  第 1 行：结点数 边数" << endl;
                cout << "  接下来 n 行：每行一个结点名（不含空格）" << endl;
                cout << "  接下来 m 行：起点 终点 权重（编号是本次导入内的 0 起始下标）" << endl;
                cout << "请输入文件路径（不能含空格）: " << endl;
                if(!(cin >> path)){
                    cout << "输入无效。" << endl;
                    break;
                }
                if(!importFromFile(g, path)){
                    cout << "无法打开文件：" << path << "，请检查路径是否正确。" << endl;
                }
                break;
            };
            case 13:{ //退出
                return 0;
            }
            default:{
                cout << "无效的操作，请重新选择。" << endl;
            }
        }
        // 输入非法时 cin 会进入错误状态，不清掉的话下一轮读不进任何东西，会无限刷屏
        if(cin.fail()){
            if(cin.eof()) return 0;                            // 输入流已经结束
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }
        // 结果先留在屏幕上让用户看清，回车之后再清屏。
        // 不能在这里直接 system("cls")：它不 flush cout，会把刚打完的结果一起抹掉。
        cout << "按回车返回菜单..." << endl;
        cin.ignore(numeric_limits<streamsize>::max(), '\n'); // 清掉这一行剩下的换行
        if(cin.get() == EOF) return 0;                       // 输入结束（重定向/管道）
        clearScreen();
    }
    return 0;
}
