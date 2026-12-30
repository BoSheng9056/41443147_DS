# 41443147

作業四

## 解題說明

本作業使用十字環狀鏈結串列實作稀疏矩陣（Matrix 與 MatrixNode），並完成以下實作功能：

- **operator>>**：輸入矩陣維度與非零項三元組，建立環狀鏈結串列
- **operator<<**：以二維矩陣格式輸出矩陣內容（非零處印數值，其餘補 0）
- **Matrix(const Matrix& a)**：複製建構子（深拷貝）
- **operator=**：指派運算子（先釋放舊空間再深拷貝）
- **~Matrix()**：解構子（將節點回收至可用空間串列 av）
- **operator+**：矩陣相加
- **operator-**：矩陣相減
- **operator***：矩陣相乘
- **Transpose()**：矩陣轉置
- **主程式選單**：提供互動式操作介面測試各項功能

### 解題策略

#### 1. 十字環狀鏈結串列與可用空間串列（av）記憶體管理
- 在 MatrixNode 中利用 head 布林值區分表頭節點（H0, H1...）與元素節點／總表頭（H），並透過 union 讓表頭節點的 next 指標與元素節點的 triple 共用記憶體空間。
- 在 Matrix 中維護靜態指標 av，配置新節點時優先透過 GetNode() 從 av 串列頭部取出舊節點重複利用，僅在 av == NULL 時才向系統 new 新節點。
- 執行解構子 ~Matrix() 時，照課本 Program 4.31 的方式逐列修改 right 指標，直接將整條 row 的節點掛回 av 前端，減少反覆配置與釋放記憶體的成本。

#### 2. 運算子多載與輸入／輸出處理
##### A. 輸入運算子（operator>>）
- 第一行先讀入矩陣總列數、總行數與非零項數 (rows, cols, terms)，接著依序讀入 terms 筆 (row, col, value)。
- 統一交由 BuildFromTriples() 過濾掉 0 值後，借用 head[t.col]->next 暫存該行尾端節點，走訪一次就同時接好橫向 right 與縱向 down 環狀串列，最後再把所有表頭節點用 next 串回 headnode。
##### B. 輸出運算子（operator<<）
- 沿著表頭 next 逐列走訪，再用 right 比對座標 (i, j)：
  - 若座標對上非零節點：輸出該節點的數值 value。
  - 其餘位置：補輸出 0，以完整的二維矩陣格式呈現。

## 程式實作

以下為程式碼：

```cpp
#include <algorithm>
#include <iostream>
using namespace std;

// ***紀錄矩陣的總資訊 (總列數, 總行數, 非零項數)
struct Triple {
    int row, col, value;
};

class Matrix;
// *****同時用於表頭節點 (header node) 與非零元素節點 (element node)
class MatrixNode {
    friend class Matrix;
    friend istream& operator>>(istream&, Matrix&);
    friend ostream& operator<<(ostream&, const Matrix&);
private:
    MatrixNode *down, *right; //down 指向同列(column)下一個節點，right 指向同行(row)下一個節點
    bool head;                //true 代表是列/行表頭節點 H0, H1...；false 代表是元素節點或總表頭 H
    union {                   //聯集，節省記憶體空間
        MatrixNode *next;
        Triple triple;        //存放 (row,col,value)
    };
    MatrixNode(bool b, Triple *t = NULL);
};

// ******MatrixNode 建構子
MatrixNode::MatrixNode(bool b, Triple *t) {
    head = b;
    if (b) {
        //表頭節點初始化：自己指向自己，形成空環狀串列
        right = down = this;
        next = this;
    } else {
        //元素節點或總表頭節點：複製傳入的 Triple 資料
        triple = *t;
        right = down = this;
    }
}

// *****稀疏矩陣類別
class Matrix {
    friend istream& operator>>(istream&, Matrix&);
    friend ostream& operator<<(ostream&, const Matrix&);
public:
    Matrix() : headnode(NULL) {}        //預設建構子
    Matrix(const Matrix& a);            //複製建構子
    ~Matrix();                          //解構子（將節點回收到 av 串列）
    Matrix& operator=(const Matrix& a); //指派運算子

    Matrix operator+(const Matrix& b) const; //矩陣相加
    Matrix operator-(const Matrix& b) const; //矩陣相減
    Matrix operator*(const Matrix& b) const; //矩陣相乘
    Matrix Transpose() const;                //矩陣轉置

private:
    MatrixNode *headnode;   //指向矩陣的總表頭節點 H
    static MatrixNode *av;  //靜態可用空間串列，所有 Matrix 共用

    static MatrixNode* GetNode(bool b, Triple *t = NULL);                           //向 av 串列或系統取得新節點
    static Matrix BuildFromTriples(int rows, int cols, Triple* triples, int count); //由三元組陣列建立環狀鏈結串列
    void CollectTriples(Triple*& out, int& count) const;                            //收集所有非零元素到動態陣列
};

// ***初始化靜態成員 av
MatrixNode* Matrix::av = NULL;

// ***優先從 av 取用，沒有才 new
MatrixNode* Matrix::GetNode(bool b, Triple *t) {
    MatrixNode *x;
    if (av) {
        //從 av 頭部取出節點重複使用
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

// ***解構子：將整張矩陣的節點串接到 av 串列回收
Matrix::~Matrix() {
    if (!headnode) return;
    MatrixNode *x = headnode->right; //x 從 H0 開始
    headnode->right = av;            //總表頭 H 接到 av 前面
    av = headnode;
    while (x != headnode) {          //逐列 (row) 回收
        MatrixNode *y = x->right;    //y 記住該列第一個元素
        x->right = av;               //整條 row 掛到 av 前端
        av = y;
        x = x->next;                 //移往下一個表頭節點 (H1, H2...)
    }
    headnode = NULL;
}

// *****由三元組陣列建構完整的矩陣環狀串列
Matrix Matrix::BuildFromTriples(int rows, int cols, Triple* triples, int count) {
    Matrix matrix;
    //過濾掉數值為 0 的無效項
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

    //建立總表頭節點 H，記錄 (總列數, 總行數, 非零項總數)
    Triple s;
    s.row = rows;
    s.col = cols;
    s.value = nzCount;

    int p = max(s.row, s.col); //表頭節點數量取 max(rows, cols)
    matrix.headnode = GetNode(false, &s);
    if (p == 0) {
        matrix.headnode->right = matrix.headnode;
        delete[] nonzero;
        return matrix;
    }

    //建立 p 個表頭節點 H[0] ~ H[p-1]
    MatrixNode **head = new MatrixNode*[p];
    for (int i = 0; i < p; i++) {
        head[i] = GetNode(true, NULL);
    }

    //逐筆將非零元素同時串入對應的 row 與 col 串列
    int currentRow = 0;
    MatrixNode *last = head[0]; //last 指向目前這一列 (row) 的最後一個節點
    for (int i = 0; i < nzCount; i++) {
        Triple t = nonzero[i];
        if (t.row > currentRow) {
            //換列時，先把上一列的尾巴指回該列頭形成環狀
            last->right = head[currentRow];
            currentRow = t.row;
            last = head[currentRow];
        }
        //新節點串接到 row 尾端 (right 方向)
        last = last->right = GetNode(false, &t);
        //借用 head[t.col]->next 暫存該行 (col) 目前的最後一個節點
        head[t.col]->next->down = last;
        head[t.col]->next = last;
    }
    //關閉最後一列的環狀串列
    last->right = head[currentRow];

    //關閉每一行 (col) 的環狀串列 (尾巴 down 指回 head[i])
    for (int i = 0; i < s.col; i++) {
        head[i]->next->down = head[i];
    }
    //將所有表頭節點用 next 串成環狀：H0 -> H1 -> ... -> H[p-1] -> H
    for (int i = 0; i < p - 1; i++) {
        head[i]->next = head[i + 1];
    }
    head[p - 1]->next = matrix.headnode;
    matrix.headnode->right = head[0]; //總表頭 H 的 right 指向 H0

    delete[] head;
    delete[] nonzero;
    return matrix;
}

// ***收集矩陣內所有非零元素到 out 陣列中
void Matrix::CollectTriples(Triple*& out, int& count) const {
    count = 0;
    out = NULL;
    if (!headnode || headnode->triple.value == 0) return;

    count = headnode->triple.value;
    out = new Triple[count];
    int idx = 0;

    //透過 next 走訪每一個列，再用 right 走訪該列所有元素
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

// *****輸入矩陣 第一行輸入「列數 行數 非零項數」，接著輸入每筆非零項「row col value」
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

// *****輸出矩陣 二維矩陣格式印出（非零處印數值，其餘補 0）
ostream& operator<<(ostream& os, const Matrix& m) {
    if (!m.headnode) return os;
    int rows = m.headnode->triple.row;
    int cols = m.headnode->triple.col;

    MatrixNode *curRow = m.headnode->right;
    for (int i = 0; i < rows; i++) {
        MatrixNode *cur = NULL;
        if (curRow != m.headnode) {
            cur = curRow->right;
        }
        for (int j = 0; j < cols; j++) {
            //座標對上 (i, j) 就印數值，否則印 0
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

// *****複製建構子 深拷貝另一個矩陣
Matrix::Matrix(const Matrix& a) : headnode(NULL) {
    if (!a.headnode) return;
    Triple* triples = NULL;
    int count = 0;
    a.CollectTriples(triples, count);
    Matrix temp = BuildFromTriples(a.headnode->triple.row, a.headnode->triple.col, triples, count);
    delete[] triples;
    headnode = temp.headnode;
    temp.headnode = NULL; //把 temp 設為 NULL，避免 temp 解構時把節點回收
}

// *****指派運算子 先釋放舊空間，再深拷貝 a
Matrix& Matrix::operator=(const Matrix& a) {
    if (this == &a) return *this; //防止自我指派 (A = A)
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

// *****矩陣相加 用雙指標合併兩個已排序的三元組陣列
Matrix Matrix::operator+(const Matrix& b) const {
    if (headnode->triple.row != b.headnode->triple.row ||
        headnode->triple.col != b.headnode->triple.col) {
        cout << "Matrix 無法相加\n";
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
            res[k++] = ta[i++]; //A 的位置較前
        } else if (ta[i].row > tb[j].row || (ta[i].row == tb[j].row && ta[i].col > tb[j].col)) {
            res[k++] = tb[j++]; //B 的位置較前
        } else {
            //位置相同 數值相加，不為 0 才存入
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
    //剩下未處理完的項目直接抄寫進去
    while (i < ca) res[k++] = ta[i++];
    while (j < cb) res[k++] = tb[j++];

    Matrix result = BuildFromTriples(headnode->triple.row, headnode->triple.col, res, k);
    delete[] ta;
    delete[] tb;
    delete[] res;
    return result;
}

// *****矩陣相減 邏輯與相加相同，B 單獨出現時加負號
Matrix Matrix::operator-(const Matrix& b) const {
    if (headnode->triple.row != b.headnode->triple.row ||
        headnode->triple.col != b.headnode->triple.col) {
        cout << "Matrix 無法相減\n";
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

// *****矩陣相乘 用 A 的列跟 B 的行做內積
Matrix Matrix::operator*(const Matrix& b) const {
    int rA = headnode->triple.row;
    int cA = headnode->triple.col;
    int rB = b.headnode->triple.row;
    int cB = b.headnode->triple.col;
    if (cA != rB) {
        cout << "Matrix 無法相乘\n\n";
        return Matrix();
    }

    //直接配置最大可能項數 rA * cB
    int count = 0;
    Triple* res = new Triple[rA * cB];

    MatrixNode *rowA = headnode->right;
    for (int i = 0; i < rA && rowA != headnode; i++, rowA = rowA->next) {
        if (rowA->right == rowA) continue; //A 的第 i 列全是 0 就跳過
        MatrixNode *colB = b.headnode->right;
        for (int j = 0; j < cB && colB != b.headnode; j++, colB = colB->next) {
            if (colB->down == colB) continue; //B 的第 j 行全是 0 就跳過
            int sum = 0;
            MatrixNode *pA = rowA->right; //沿著 A 的第 i 列往右
            MatrixNode *pB = colB->down;  //沿著 B 的第 j 行往下
            while (pA != rowA && pB != colB) {
                if (pA->triple.col < pB->triple.row) {
                    pA = pA->right;
                } else if (pA->triple.col > pB->triple.row) {
                    pB = pB->down;
                } else {
                    //當 A 的 col 等於 B 的 row 時才能相乘累加
                    sum += pA->triple.value * pB->triple.value;
                    pA = pA->right;
                    pB = pB->down;
                }
            }
            if (sum != 0) {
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

// *****轉置矩陣 交換每個非零項的 row 與 col，並交換總行、列數後重建
Matrix Matrix::Transpose() const {
    if (!headnode) return Matrix();
    int rows = headnode->triple.row;
    int cols = headnode->triple.col;
    int count = headnode->triple.value;

    Triple* transposed = (count > 0) ? new Triple[count] : NULL;
    int idx = 0;

    //沿著原本的 row 依序掃描，再把 col 換成 row，並依 col (新 row) 順序重建
    for (int j = 0; j < cols; j++) {
        MatrixNode *curRow = headnode->right;
        while (curRow != headnode) {
            MatrixNode *cur = curRow->right;
            while (cur != curRow) {
                if (cur->triple.col == j) {
                    transposed[idx].row = cur->triple.col;
                    transposed[idx].col = cur->triple.row;
                    transposed[idx].value = cur->triple.value;
                    idx++;
                }
                cur = cur->right;
            }
            curRow = curRow->next;
        }
    }

    Matrix result = BuildFromTriples(cols, rows, transposed, count);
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
        cout << "\n======== Matrix =======\n\n";
        cout << "1. (A + B)\n";
        cout << "2. (A - B)\n";
        cout << "3. (A * B)\n";
        cout << "4. Transpose\n";
        cout << "5. Show A and B\n";
        cout << "0. Exit\n";
        cout << "選擇: ";
        if (!(cin >> choice)) break;

        cout << "\n";
        switch (choice) {
            case 1:
                cout << "A + B:\n" << (A + B) << "=======================\n";
                break;
            case 2:
                cout << "A - B:\n" << (A - B) << "=======================\n";
                break;
            case 3:
                cout << "A * B:\n" << (A * B) << "=======================\n";
                break;
            case 4:
                cout << "轉置 A:\n" << A.Transpose() << "\n";
                cout << "轉置 B:\n" << B.Transpose() << "=======================\n";
                break;
            case 5:
                cout << "A:\n" << A << "\n";
                cout << "B:\n" << B << "=======================\n";
                break;
            case 0:
                return 0;
            default:
                cout << "請重新選擇\n\n";
                break;
        }
    }

    return 0;
}
```

## 效能分析

設 $n = \max(\text{row}, \text{col})$，$t$ 為矩陣中的非零項總數（$0 \le t \le n^2$）。

| 運算or函式 | 時間複雜度(Time)         | 空間複雜度(Space) | 說明                                                               |
| ---       | ---                      | ---               | ---                                                              |
| GetNode() | $O(1)$                   | $O(1)$           | 直接從可用空間串列 av 前端取出節點或 new                             |
| ~Matrix() | $O(n)$                   | $O(1)$           | 透過 right 與 next 指標逐列將節點一次掛回 av                         |
| BuildFromTriples()                   | $O(n + t)$       | $O(n + t)$ | 建立 $p = \max(r, c)$ 個表頭並將 $t$ 個非零項串進列與行 |
| CollectTriples()                     | $O(n + t)$       | $O(t)$ | 走訪所有表頭與非零元素收集成三元組陣列                       |
| Matrix(const Matrix&) / operator=    | $O(n + t)$       | $O(n + t)$ | 收集非零項並重新呼叫 BuildFromTriples() 深拷貝          |
| operator+ / operator-                | $O(n + t)$       | $O(n + t)$ | 雙指標合併兩個已排序的三元組陣列再重建結果               |
| operator* | $O(n^2 + n \cdot t)$     | $O(n^2)$         | 直接沿著 A 的列與 B 的行做內積，暫存陣列配置 rA * cB                  |
| Transpose() | $O(n \cdot (n + t))$   | $O(n + t)$       | 依原本的 col 順序掃描全部列並交換行列重建                             |
| operator>> | $O(n + t)$              | $O(n + t)$       | 依序讀入 $t$ 筆三元組並建立十字環狀串列                               |
| operator<< | $O(n^2)$                | $O(1)$           | 雙層迴圈走訪所有 (i, j) 座標，非零印值、其餘補 0                      |

## 測試與驗證

### 測試案例

| 測試案例 | 輸入矩陣A | 輸入矩陣B | 輸入操作 | 預期輸出 | 實際輸出 |
|--|--|--|--|--|--|
| 測試一 | $A$<br> 3 3 3<br>0 0 2<br>0 2 -1<br>2 1 4 | $B$<br> 3 3 3<br>0 0 -2<br>1 2 5<br>2 1 2 | `1` ($A + B$)<br>`2` ($A - B$)<br>`3` ($A \times B$)<br>`4` (轉置 $A, B$) | $A + B$<br>0 0 -1<br>0 0 5<br>0 6 0<br>$A - B$<br>4 0 -1<br>0 0 -5<br>0 2 0<br>$A \times B$<br>-4 -2 0<br>0 0 0<br>0 0 20<br>$A^T$<br>2 0 0<br>0 0 4<br>-1 0 0<br>$B^T$<br>-2 0 0<br>0 0 2<br>0 5 0 | $A + B$<br>0 0 -1<br>0 0 5<br>0 6 0<br>$A - B$<br>4 0 -1<br>0 0 -5<br>0 2 0<br>$A \times B$<br>-4 -2 0<br>0 0 0<br>0 0 20<br>$A^T$<br>2 0 0<br>0 0 4<br>-1 0 0<br>$B^T$<br>-2 0 0<br>0 0 2<br>0 5 0 |
| 測試二 | $A$<br> 2 2 2<br>0 0 2<br>1 1 4 | $B$<br> 2 2 2<br>0 1 -3<br>1 0 5 | `1` ($A + B$)<br>`2` ($A - B$)<br>`3` ($A \times B$)<br>`4` (轉置 $A, B$) | $A + B$<br>2 -3<br>5 4<br>$A - B$<br>2 3<br>-5 4<br>$A \times B$<br>0 -6<br>20 0<br>$A^T$<br>2 0<br>0 4<br>$B^T$<br>0 5<br>-3 0 | $A + B$<br>2 -3<br>5 4<br>$A - B$<br>2 3<br>-5 4<br>$A \times B$<br>0 -6<br>20 0<br>$A^T$<br>2 0<br>0 4<br>$B^T$<br>0 5<br>-3 0 |



### 編譯與執行指令

```shell
$ g++ -O2 Polynomial_Chain.cpp -o Polynomial_Chain.exe
$ Polynomial_Chain.exe
```


## 申論及開發報告

### 使用帶有標頭節點的環狀鏈結串列與可用空間串列的原因

在這次做業中，使用"帶有標頭節點的環狀鏈結串列、可用空間串列"來實作多項式ADT的原因:

1. **透過link指標首尾相接，新增節點更快速**  
    一般單向串列的最後一個節點 link 會指向 NULL，加新資料時常要判斷是不是空串列；但環狀串列直接讓最後一個節點的 link 指回標頭節點(last->link = head)，變成一個封閉的圓圈。搭配 last 指標記住尾巴的位置，每次新增項次時，只要改寫 newNode->link 跟 last->link 就能直接接在尾端，不用從頭重找。

   
2. **直接改接link指標回收記憶體(Available Space List)**  
   以前刪除串列都要從頭到尾一個一個 delete，資料很多就會比較慢。作業裡用靜態指標 av 建了一個回收的地方，當多項式要清空或結束時，直接把整段串列頭尾的 link 接到 av (last->link = av; av = head->link;)，在 $O(1)$ 時間內就能一次把所有節點收起來，下次要新增多項式時直接從 av 拿來重複用，省去一直向系統重新要記憶體的時間。  

   
3. **透過運算子多載(Operator Overloading)讓操作更直覺)**  
   作業裡面重載了 >>、<<、+、-、* 還有 = 等等的運算子，讓多項式物件能像一般變數一樣直接用 cin >> p1、cout << p1 + p2 來輸入、計算與顯示結果，呼叫起來直覺好懂，也可以讓主程式的邏輯變得更乾淨。


