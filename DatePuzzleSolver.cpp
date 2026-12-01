#include <iostream>
#include <vector> //我感觉这个库可以优化掉，但我有点懒
#include <queue>  //剪枝需要广度优先搜索
#include <chrono> //计算运行时间

// 定义一个表示拼图块的类, 这个类比较简单所以函数直接写在里面
class Piece
{
public:
    int len = 0, hei = 0;                // 拼图块的长度和高度
    std::vector<std::vector<int>> Shape; // 拼图块的形状，用二维数组表示
    Piece() = default; // 基础构造函数，为了避免一些bug
    Piece(std::vector<std::vector<int>> s) : Shape(s) // 从数组构造Piece
        { Set_lh(); }

    void Set_lh(void){ // 设置拼图块的长度和高度
        len = Shape[0].size(); // 更新长度
        hei = Shape.size();    // 更新高度
    }

    void FlipOver(void){ // 翻转拼图块
        std::vector<std::vector<int>> Tem = Shape; // 临时数组存储原始形状
        for (int i = 0; i < hei; i++){
            for (int j = 0; j < len; j++){
                Shape[i][j] = Tem[i][len - j - 1]; // 沿垂直轴翻转形状
            }
        }
    }

    void Rotate(void){ // 旋转拼图块
        std::vector<std::vector<int>> Tem(Shape[0].size(), std::vector<int>(Shape.size())); // 创建一个临时数组存储旋转后的形状
        for (int i = 0; i < hei; i++) {
            for (int j = 0; j < len; j++){
                Tem[j][hei - i - 1] = Shape[i][j]; // 旋转90度
            }
        }
        Shape.swap(Tem); // 更新拼图块的形状
        Set_lh();        // 重新设置长度和高度
    }
};

// 定义一个表示拼图地图的类
class Map
{
private:
    int map[9][6] = {{0}};        // 拼图地图，用二维数组表示
    int len = 6, hei = 9; // 地图的长度和高度
    Piece Puz[9];         // 存储9个拼图块
    Piece ori[9][8];      // 存储每个拼图块的所有朝向

public:
    Map();                                       // 初始化地图和拼图块
    void ShowMap(void) const;                    // 显示地图
    bool PlaceCell(int x, int y, int N);         // 在地图上放置一个单元格
    bool PlaceDate(int mon, int day, int wek);   // 在地图上放置日期信息
    bool PlacePiece(int x, int y, int p, int o); // 在地图上放置一个拼图块
    void RemoveP(int P);                         // 移除一个拼图块
    bool SOLVE(int P);                           // 解决拼图问题
    bool Check(void) const;                      // 检查地图是否满足条件
};

// 构造函数的实现
Map::Map()
    : Puz{ // 9个拼图片，由Piece的构造函数从二维数组构造
        Piece({{1,0,0,0,0},
               {1,1,1,1,1}}),
        Piece({{2,0,0},
               {2,2,2},
               {2,0,2}}),
        Piece({{3,0},
               {3,3},
               {3,3}}),
        Piece({{0,4,0,0},
               {0,4,0,0},
               {4,4,4,4}}),
        Piece({{5,5,0,0},
               {0,5,5,5}}),
        Piece({{6,0,0,0},
               {6,0,0,0},
               {6,6,6,6}}),
        Piece({{7,0,0,0},
               {7,7,7,7}}),
        Piece({{0,8,0,0},
               {0,8,8,8},
               {8,8,0,0}}),
        Piece({{0,9,0,0,0},
               {9,9,9,9,9}})
      }
{ // 这里还在构造函数
    // 生成所有拼图片的所有朝向
    for(int i = 0; i < 9; i++){
        for(int f = 0; f < 2; f++){
            for(int r = 0; r < 4; r++){
                ori[i][r + 4 * f] = Puz[i];
                Puz[i].Rotate();
            }
            Puz[i].FlipOver();
        }
    }
}

// 在地图上放置一个单元格
bool Map::PlaceCell(int x, int y, int N)
{
    if (N == 0) return true;     // 先检测是否需要覆盖值
    if (map[y][x]) return false; // 再检测是否已经被占用
    map[y][x] = N;
    return true;
}

// 在地图上放置日期信息
bool Map::PlaceDate(int mon, int day, int wek)
{
    if (mon < 1 || mon > 12 || day < 1 || day > 31 || wek < 1 || wek > 7) // 检查日期是否合法
        return false;
    mon--; day--;
    PlaceCell((mon) % 6, (int)(mon / 6), 10);     // 放置月份信息
    PlaceCell((day) % 6, (int)(day / 6) + 2, 10); // 放置日期信息
    PlaceCell(wek % 4 + 2, (int)(wek / 4) + 7, 10); // 放置星期信息
    return true;
}

// 在地图上放置一个拼图块
bool Map::PlacePiece(int x, int y, int P, int o)
{ // 参数代表: 在(x,y)把P拼图以o朝向摆放
    for (int i = 0; i < ori[P-1][o].hei; i++){
        for (int j = 0; j < ori[P-1][o].len; j++){
            if (!PlaceCell(x + j, y + i, ori[P-1][o].Shape[i][j])){ // 放置拼图块的每个单元格
                RemoveP(P); // 如果放置失败，移除已放置的部分
                return false;
            }
        }
    }
    return true;
}

// 移除一个拼图块
void Map::RemoveP(int P)
{
    for (int i = 0; i < 9; i++){
        for (int j = 0; j < 6; j++){
            if (map[i][j] == P) map[i][j] = 0;
        }
    }
}

// 显示地图
void Map::ShowMap(void) const
{
    for (int i = 0; i < 9; i++){
        for (int j = 0; j < 6; j++){
            std::cout << map[i][j] % 10; // 输出地图的每个单元格值
        }
        std::cout << "\n";
    }
}

// 解决拼图问题
// 深度优先算法（递归算法）, 这里的参数代表递归层数
bool Map::SOLVE(int P)
{
    // std::system("cls"); // 清屏
    // ShowMap(); // 显示当前地图状态
    if (P > 9) return true; // 所有拼图片放下就结束了
    for (int o = 0; o < 8; o++) {  // 遍历所有可能的摆放朝向
        for (int y = 0; y + ori[P-1][o].hei <= hei; y++) // 遍历所有可能的摆放位置
            for (int x = 0; x + ori[P-1][o].len <= len; x++)
                if (PlacePiece(x, y, P, o)) {  // 尝试放下这一片拼图
                    if (Check() && SOLVE(P + 1)) // 检查剪枝并递归解决下一片
                        return true; 
                    RemoveP(P);  // 本分支不成功就得重新摆这一片拼图
                }
    }
    return false;
}

// 检查地图是否有空间小于等于4的空用来剪枝, 广度优先搜索
bool Map::Check(void) const
{
    int dy[4] = {1, -1, 0, 0}; // 定义上下左右的偏移量
    int dx[4] = {0, 0, 1, -1};
    int m[9][6];
    for(int i=0; i<9; i++) // 复制地图
        for(int j=0; j<6; j++)
            m[i][j]=map[i][j];

    for (int i = 0; i < hei; i++){
        for (int j = 0; j < len; j++){
            if (m[i][j] == 0){                          // 如果发现空单元格
                std::queue<std::pair<int, int>> island; // 广度优先搜索要用
                island.push({i, j});                    // 将空单元格加入队列
                m[i][j] = 1;                            // 标记为已访问
                int check = 0;                          // 记录空区域的大小
                while (!island.empty()){          // 看看这个空格连着多少空格
                    int y = island.front().first; // 获取队列中的单元格坐标
                    int x = island.front().second;
                    island.pop();
                    check++; // 空区域大小加1
                    for (int d = 0; d < 4; d++){   // 遍历上下左右
                        // 计算相邻单元格的坐标
                        int ny = std::max(std::min(hei - 1, y + dy[d]), 0);
                        int nx = std::max(std::min(len - 1, x + dx[d]), 0);
                        if (m[ny][nx] == 0) {      // 如果相邻单元格为空
                            island.push({ny, nx}); // 加入队列
                            m[ny][nx] = 1;         // 标记为已访问
                        }
                    }
                }
                if (check < 5)
                    return false; // 如果空区域小于5，返回false剪枝
            }
        }
    }
    return true; // 如果所有空区域都满足条件，返回true
}

// 主函数
int main()
{
    Map Puzzle; // 创建一个拼图地图对象
    int m=3, d=2, w=5; // 定义月份、日期和星期的变量
    do{
        std::cout << "Input Date(Month, Day, Week)(int):";
        std::cin >> m >> d >> w;        // 输入日期
    }while(!Puzzle.PlaceDate(m, d, w)); // 在地图上放置日期信息
    std::cout << "Solving...\n";

    auto t0 = std::chrono::high_resolution_clock::now();
    bool ok = Puzzle.SOLVE(1);
    auto t1 = std::chrono::high_resolution_clock::now();

    if (ok){
        double elapsed = std::chrono::duration<double>(t1 - t0).count();
        std::cout << "Solved! Time: " << elapsed << "s" << std::endl;
        Puzzle.ShowMap(); }
    else{
        std::cout << "No solution found." << std::endl;
    }

    return 0;
}
