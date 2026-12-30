#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
using namespace std;

// ***紀錄矩陣的總資訊 (總列數, 總行數, 非零項數)
struct Triple {
    int row, col, value;
};

// ***比較，用於 sort()，依照 row 由小到大排序，若 row 相同則依 col 由小到大排序
bool CompareTriple(const Triple& a, const Triple& b) {
    if (a.row != b.row) return a.row < b.row;
    return a.col < b.col;
}


class Matrix; 
// *****同時用於表頭節點 (header node) 與非零元素節點 (element node)
class MatrixNode {
    friend class Matrix;
    friend istream& operator>>(istream&, Matrix&);
    friend ostream& operator<<(ostream&, const Matrix&);
private:
    MatrixNode *down, *right; // down 指向同列(column)下一個節點，right 指向同行(row)下一個節點
    bool head;                // true 代表是列/行表頭節點 H0, H1...；false 代表是元素節點或總表頭 H
    union {                   // 聯集，節省記憶體空間
        MatrixNode *next;     
        Triple triple;        // 存放 (row,col,value)
    };
    MatrixNode(bool b, Triple *t = NULL);
};

// ******MatrixNode 建構子
MatrixNode::MatrixNode(bool b, Triple *t) {
    head = b;
    if (b) {
        // 表頭節點初始化：自己指向自己，形成空環狀串列
        right = down = this;
        next = this;
    } else {
        // 元素節點或總表頭節點：複製傳入的 Triple 資料
        triple = *t;
        right = down = this;
    }
}

// 稀疏矩陣類別
class Matrix {
    friend istream& operator>>(istream&, Matrix&);
    friend ostream& operator<<(ostream&, const Matrix&);
public:
    Matrix() : headnode(NULL) {}      //預設建構子
    Matrix(const Matrix& a);          //複製建構子
    ~Matrix();                        //解構子（將節點回收到 av 串列）
    Matrix& operator=(const Matrix& a); //指派運算子

    Matrix operator+(const Matrix& b) const; //矩陣相加
    Matrix operator-(const Matrix& b) const; //矩陣相減
    Matrix operator*(const Matrix& b) const; //矩陣相乘
    Matrix Transpose() const;                //矩陣轉置

    bool IsEmpty() const { return headnode == NULL; }

private:
    MatrixNode *headnode;     // 指向矩陣的總表頭節點 H
    static MatrixNode *av;    // 靜態可用空間串列 (Available-Space List)，所有 Matrix 共用

    // 向系統或 av 串列取得一個新節點
    static MatrixNode* GetNode(bool b, Triple *t = NULL);
    // 核心輔助函式：由三元組陣列建立出課本格式的多重環狀鏈結串列
    static Matrix BuildFromTriples(int rows, int cols, Triple* triples, int count);
    // 輔助函式：走訪目前矩陣，將所有非零元素收集到動態陣列中
    void CollectTriples(Triple*& out, int& count) const;
};

// ***初始化靜態成員 av
MatrixNode* Matrix::av = NULL;

// ***優先從 av 取用，沒有才 new
MatrixNode* Matrix::GetNode(bool b, Triple *t) {
    MatrixNode *x;
    if (av) {
        // 從 av 串列頭部拔出一個節點重複使用
        x = av;
        av = av->right;
        x->head = b;
        if (b) {
            x->right = x->down = x;
            x->next = x;
        } else {
            x->triple = *t;
            x->right = x->down = x;
        }
    } else {
        x = new MatrixNode(b, t);
    }
    return x;
}

// 解構子：照課本 Program 4.31 將整張矩陣的節點串接到 av 串列回收
Matrix::~Matrix() {
    if (!headnode) return;
    MatrixNode *x = headnode->right; // x 從 H0 開始
    headnode->right = av;            // 將總表頭 H 接到 av 前面
    av = headnode;
    while (x != headnode) {          // 逐列 (row) 回收
        MatrixNode *y = x->right;    // y 記住該列的第一個元素
        x->right = av;               // 把整條 row 串列直接掛到 av 前端
        av = y;
        x = x->next;                 // 移往下一個表頭節點 (H1, H2...)
    }
    headnode = NULL;
}

// 由三元組陣列建構完整的稀疏矩陣環狀串列
Matrix Matrix::BuildFromTriples(int rows, int cols, Triple* triples, int count) {
    Matrix matrix;
    // 1. 過濾掉數值為 0 的無效項
    int nzCount = 0;
    for (int i = 0; i < count; i++) {
        if (triples[i].value != 0) nzCount++;
    }

    Triple* nonzero = (nzCount > 0) ? new Triple[nzCount] : NULL;
    int idx = 0;
    for (int i = 0; i < count; i++) {
        if (triples[i].value != 0) {
            nonzero[idx++] = triples[i];
        }
    }

    // 2. 確保三元組照 row 優先、col 次之排序，方便後續串接
    if (nzCount > 1) {
        sort(nonzero, nonzero + nzCount, CompareTriple);
    }

    // 3. 建立總表頭節點 H，記錄 (總列數, 總行數, 非零項總數)
    Triple s;
    s.row = rows;
    s.col = cols;
    s.value = nzCount;

    int p = max(s.row, s.col); // 表頭節點數量取 max(rows, cols)
    matrix.headnode = GetNode(false, &s);
    if (p == 0) {
        matrix.headnode->right = matrix.headnode;
        delete[] nonzero;
        return matrix;
    }

    // 4. 建立 p 個表頭節點 H[0] ~ H[p-1]
    MatrixNode **head = new MatrixNode*[p];
    for (int i = 0; i < p; i++) {
        head[i] = GetNode(true, NULL);
    }

    // 5. 逐筆將非零元素同時串入對應的 row 串列與 col 串列
    int currentRow = 0;
    MatrixNode *last = head[0]; // last 指向目前這一列 (row) 的最後一個節點
    for (int i = 0; i < nzCount; i++) {
        Triple t = nonzero[i];
        if (t.row > currentRow) {
            // 換列了：先把上一列的尾巴指回該列頭，形成環狀
            last->right = head[currentRow];
            currentRow = t.row;
            last = head[currentRow];
        }
        // 建立新節點並串接到 row 尾端 (right 方向)
        last = last->right = GetNode(false, &t);
        // 借用 head[t.col]->next 當作暫存指標，記錄該行 (col) 目前的最後一個節點
        head[t.col]->next->down = last;
        head[t.col]->next = last;
    }
    // 關閉最後一列的環狀串列
    last->right = head[currentRow];

    // 6. 關閉每一行 (col) 的環狀串列 (尾巴 down 指回 head[i])
    for (int i = 0; i < s.col; i++) {
        head[i]->next->down = head[i];
    }
    // 7. 把所有表頭節點用 next 串成一個環狀串列：H0 -> H1 -> ... -> H[p-1] -> H
    for (int i = 0; i < p - 1; i++) {
        head[i]->next = head[i + 1];
    }
    head[p - 1]->next = matrix.headnode;
    matrix.headnode->right = head[0]; // 總表頭 H 的 right 指向 H0

    delete[] head;
    delete[] nonzero;
    return matrix;
}

// 收集矩陣內所有非零元素到 out 陣列中
void Matrix::CollectTriples(Triple*& out, int& count) const {
    count = 0;
    out = NULL;
    if (!headnode || headnode->triple.value == 0) return;

    count = headnode->triple.value;
    out = new Triple[count];
    int idx = 0;

    // 透過表頭 next 依序走訪每一列，再用 right 走訪該列所有元素
    MatrixNode *curRow = headnode->right;
    while (curRow != headnode) {
        MatrixNode *cur = curRow->right;
        while (cur != curRow) {
            out[idx++] = cur->triple;
            cur = cur->right;
        }
        curRow = curRow->next;
    }
}

// 讀入矩陣：第一行輸入「列數 行數 非零項數」，接著輸入每筆「row col value」
istream& operator>>(istream& is, Matrix& matrix) {
    Triple s;
    if (!(is >> s.row >> s.col >> s.value)) return is;
    Triple* triples = (s.value > 0) ? new Triple[s.value] : NULL;
    for (int i = 0; i < s.value; i++) {
        is >> triples[i].row >> triples[i].col >> triples[i].value;
    }
    matrix = Matrix::BuildFromTriples(s.row, s.col, triples, s.value);
    delete[] triples;
    return is;
}

// 輸出矩陣：以完整二維矩陣格式印出（非零處印數值，其餘補 0）
ostream& operator<<(ostream& os, const Matrix& m) {
    if (!m.headnode) {
        os << "Empty Matrix\n";
        return os;
    }
    int rows = m.headnode->triple.row;
    int cols = m.headnode->triple.col;

    MatrixNode *curRow = m.headnode->right;
    for (int i = 0; i < rows; i++) {
        MatrixNode *cur = NULL;
        if (curRow != m.headnode) {
            cur = curRow->right;
        }
        for (int j = 0; j < cols; j++) {
            // 若目前節點的座標剛好對上 (i, j) 就印出數值，否則印 0
            if (cur && cur != curRow && cur->triple.row == i && cur->triple.col == j) {
                os << cur->triple.value << " ";
                cur = cur->right;
            } else {
                os << "0 ";
            }
        }
        os << "\n";
        if (curRow != m.headnode) {
            curRow = curRow->next;
        }
    }
    return os;
}

// 複製建構子：深拷貝另一個矩陣
Matrix::Matrix(const Matrix& a) : headnode(NULL) {
    if (!a.headnode) return;
    Triple* triples = NULL;
    int count = 0;
    a.CollectTriples(triples, count);
    Matrix temp = BuildFromTriples(a.headnode->triple.row, a.headnode->triple.col, triples, count);
    delete[] triples;
    headnode = temp.headnode;
    temp.headnode = NULL; // 轉移所有權，避免 temp 離開函式時把節點回收
}

// 指派運算子：先釋放舊空間，再深拷貝 a
Matrix& Matrix::operator=(const Matrix& a) {
    if (this == &a) return *this; // 防止自我指派 (A = A)
    this->~Matrix();
    if (a.headnode) {
        Triple* triples = NULL;
        int count = 0;
        a.CollectTriples(triples, count);
        Matrix temp = BuildFromTriples(a.headnode->triple.row, a.headnode->triple.col, triples, count);
        delete[] triples;
        headnode = temp.headnode;
        temp.headnode = NULL;
    }
    return *this;
}

// 矩陣相加：使用雙指標合併兩個已排序的三元組陣列
Matrix Matrix::operator+(const Matrix& b) const {
    if (!headnode || !b.headnode) {
        cout << "Matrix is empty\n";
        return Matrix();
    }
    if (headnode->triple.row != b.headnode->triple.row ||
        headnode->triple.col != b.headnode->triple.col) {
        cout << "Matrix dimensions do not match for addition\n";
        return Matrix();
    }
    Triple *ta = NULL, *tb = NULL;
    int ca = 0, cb = 0;
    CollectTriples(ta, ca);
    b.CollectTriples(tb, cb);

    Triple* res = (ca + cb > 0) ? new Triple[ca + cb] : NULL;
    int i = 0, j = 0, k = 0;
    while (i < ca && j < cb) {
        if (ta[i].row < tb[j].row || (ta[i].row == tb[j].row && ta[i].col < tb[j].col)) {
            res[k++] = ta[i++]; // A 的位置較前面
        } else if (ta[i].row > tb[j].row || (ta[i].row == tb[j].row && ta[i].col > tb[j].col)) {
            res[k++] = tb[j++]; // B 的位置較前面
        } else {
            // 位置相同：數值相加，不為 0 才存入結果
            int sum = ta[i].value + tb[j].value;
            if (sum != 0) {
                res[k].row = ta[i].row;
                res[k].col = ta[i].col;
                res[k].value = sum;
                k++;
            }
            i++;
            j++;
        }
    }
    // 將剩餘未處理完的項目直接抄寫進去
    while (i < ca) res[k++] = ta[i++];
    while (j < cb) res[k++] = tb[j++];

    Matrix result = BuildFromTriples(headnode->triple.row, headnode->triple.col, res, k);
    delete[] ta;
    delete[] tb;
    delete[] res;
    return result;
}

// 矩陣相減：邏輯與相加相同，B 單獨出現時要加負號
Matrix Matrix::operator-(const Matrix& b) const {
    if (!headnode || !b.headnode) {
        cout << "Matrix is empty\n";
        return Matrix();
    }
    if (headnode->triple.row != b.headnode->triple.row ||
        headnode->triple.col != b.headnode->triple.col) {
        cout << "Matrix dimensions do not match for subtraction\n";
        return Matrix();
    }
    Triple *ta = NULL, *tb = NULL;
    int ca = 0, cb = 0;
    CollectTriples(ta, ca);
    b.CollectTriples(tb, cb);

    Triple* res = (ca + cb > 0) ? new Triple[ca + cb] : NULL;
    int i = 0, j = 0, k = 0;
    while (i < ca && j < cb) {
        if (ta[i].row < tb[j].row || (ta[i].row == tb[j].row && ta[i].col < tb[j].col)) {
            res[k++] = ta[i++];
        } else if (ta[i].row > tb[j].row || (ta[i].row == tb[j].row && ta[i].col > tb[j].col)) {
            res[k].row = tb[j].row;
            res[k].col = tb[j].col;
            res[k].value = -tb[j].value;
            k++;
            j++;
        } else {
            int diff = ta[i].value - tb[j].value;
            if (diff != 0) {
                res[k].row = ta[i].row;
                res[k].col = ta[i].col;
                res[k].value = diff;
                k++;
            }
            i++;
            j++;
        }
    }
    while (i < ca) res[k++] = ta[i++];
    while (j < cb) {
        res[k].row = tb[j].row;
        res[k].col = tb[j].col;
        res[k].value = -tb[j].value;
        k++;
        j++;
    }

    Matrix result = BuildFromTriples(headnode->triple.row, headnode->triple.col, res, k);
    delete[] ta;
    delete[] tb;
    delete[] res;
    return result;
}

// 矩陣相乘：利用 A 的列 (right) 與 B 的行 (down) 直接做稀疏內積
Matrix Matrix::operator*(const Matrix& b) const {
    if (!headnode || !b.headnode) {
        cout << "Matrix is empty\n";
        return Matrix();
    }
    int rA = headnode->triple.row;
    int cA = headnode->triple.col;
    int rB = b.headnode->triple.row;
    int cB = b.headnode->triple.col;
    if (cA != rB) {
        cout << "Matrix dimensions do not match for multiplication\n";
        return Matrix();
    }

    int capacity = 16; // 動態陣列初始容量
    int count = 0;
    Triple* res = new Triple[capacity];

    MatrixNode *rowA = headnode->right;
    for (int i = 0; i < rA && rowA != headnode; i++, rowA = rowA->next) {
        if (rowA->right == rowA) continue; // A 的第 i 列全是 0，跳過
        MatrixNode *colB = b.headnode->right;
        for (int j = 0; j < cB && colB != b.headnode; j++, colB = colB->next) {
            if (colB->down == colB) continue; // B 的第 j 行全是 0，跳過
            int sum = 0;
            MatrixNode *pA = rowA->right; // 沿 A 的第 i 列往右走
            MatrixNode *pB = colB->down;  // 沿 B 的第 j 行往下走
            while (pA != rowA && pB != colB) {
                if (pA->triple.col < pB->triple.row) {
                    pA = pA->right;
                } else if (pA->triple.col > pB->triple.row) {
                    pB = pB->down;
                } else {
                    // 當 A 的 col 等於 B 的 row 時才能相乘累加
                    sum += pA->triple.value * pB->triple.value;
                    pA = pA->right;
                    pB = pB->down;
                }
            }
            if (sum != 0) {
                // 若空間滿了，就倍增陣列大小
                if (count == capacity) {
                    capacity *= 2;
                    Triple* newRes = new Triple[capacity];
                    for (int t = 0; t < count; t++) newRes[t] = res[t];
                    delete[] res;
                    res = newRes;
                }
                res[count].row = i;
                res[count].col = j;
                res[count].value = sum;
                count++;
            }
        }
    }

    Matrix result = BuildFromTriples(rA, cB, res, count);
    delete[] res;
    return result;
}

// 矩陣轉置：交換每個非零項的 row 與 col，並交換總列數與總行數後重建
Matrix Matrix::Transpose() const {
    if (!headnode) return Matrix();
    Triple* triples = NULL;
    int count = 0;
    CollectTriples(triples, count);

    Triple* transposed = (count > 0) ? new Triple[count] : NULL;
    for (int i = 0; i < count; i++) {
        transposed[i].row = triples[i].col;
        transposed[i].col = triples[i].row;
        transposed[i].value = triples[i].value;
    }

    Matrix result = BuildFromTriples(headnode->triple.col, headnode->triple.row, transposed, count);
    delete[] triples;
    delete[] transposed;
    return result;
}

int main() {
    Matrix A, B;
    cout << "輸入 Matrix A (rows cols terms, then row col value):\n";
    cin >> A;
    cout << "輸入 Matrix B (rows cols terms, then row col value):\n";
    cin >> B;

    cout << "\n" << A << "\n" << B << "\n";

    int choice;
    while (true) {
        cout << "1. (A + B)\n";
        cout << "2. (A - B)\n";
        cout << "3. (A * B)\n";
        cout << "4. Transpose\n";
        cout << "5. Show A and B\n";
        cout << "0. Exit\n";
        cout << "Choose: ";
        if (!(cin >> choice)) break;

        cout << "\n";
        switch (choice) {
            case 1: {
                Matrix res = A + B;
                if (!res.IsEmpty()) cout << "A + B:\n" << res << "\n";
                else cout << "\n";
                break;
            }
            case 2: {
                Matrix res = A - B;
                if (!res.IsEmpty()) cout << "A - B:\n" << res << "\n";
                else cout << "\n";
                break;
            }
            case 3: {
                Matrix res = A * B;
                if (!res.IsEmpty()) cout << "A * B:\n" << res << "\n";
                else cout << "\n";
                break;
            }
            case 4:
                cout << "Transpose of A:\n" << A.Transpose() << "\n";
                cout << "Transpose of B:\n" << B.Transpose() << "\n";
                break;
            case 5:
                cout << "A:\n" << A << "\n";
                cout << "B:\n" << B << "\n";
                break;
            case 0:
                return 0;
            default:
                cout << "Invalid choice. Please try again.\n\n";
                break;
        }
    }

    return 0;
}
