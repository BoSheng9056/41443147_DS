# 41443147

作業三

## 解題說明

1. 依序實作 ChainNode、ChainIterator、Chain 與帶有標頭節點的環狀鏈結串列 CircularListWithHeader 樣板類別，並整合可用空間串列（Available Space List）進行節點回收管理。
2. 實作 Polynomial 樣板類別，以帶有標頭節點的環狀鏈結串列儲存多項式的非零項（包含係數 coef、指數 exp 與鏈結指標 link）。
3. 實作多項式的完整運算與操作介面：（operator>>）、（operator<<）、（Copy Constructor）、（operator=）、（Destructor）、（operator+）、（operator-）、（operator*）、（Evaluate）。

### 解題策略

#### 1. 可用空間串列（Available Space List）記憶體管理
- 在 CircularListWithHeader 中維護靜態指標 av，配置新節點時優先透過 GetNode() 從 av 串列取出舊節點重複利用，僅在 av == NULL 時才向系統呼叫 new 配置新記憶體。
- 清空多項式或執行解構子時，透過 Clear() 直接修改首尾指標將整段節點串接回 av 串列前端，使整條多項式的節點回收時間複雜度降至 $O(1)$，並在程式結束前呼叫 FreeAvailableList() 統一釋放記憶體。
#### 2.運算子多載與輸入處理
##### A. 輸入運算子
- 依照題目外部表示法格式 $n, c_1, e_1, c_2, e_2, ..., c_n, e_n$，先讀取總項數 $n$，再透過迴圈依序讀入 $n$ 組係數 c 與指數 e
- 若係數 c != 0，則呼叫 InsertBack() 將該項插入環狀串列尾端。
##### B. 輸出運算子
- 根據指數e分為三種輸出
    - $e=0$ : 輸出 $c$ (常數項)
    - $e=1$ : 輸出 $cX$ (一次方)
    - $e>1$ : 輸出 $cX^e$ (比一次多的次方)

## 程式實作

以下為程式碼：

```cpp
#include<algorithm>
#include<cmath>
#include<cstdio>
#include<cstring>
#include<cstdlib>
#include<fstream>
#include<iostream>
#include<sstream>
#include<string>
using namespace std;

//宣告三個class
template <class T> class Chain;
template <class T> class ChainIterator;
template <class T> class CircularListWithHeader;

//=====template <class T> class ChainNode======
template <class T>
class ChainNode {
    friend class Chain<T>;
    friend class ChainIterator<T>;
    friend class CircularListWithHeader<T>;
    template <class U> friend class Polynomial;
public:
    ChainNode() : link(NULL) {}
    ChainNode(const T& element, ChainNode<T>* next = NULL) {
        data = element;
        link = next;
    }
private:
    T data;             //節點資料 (在多項式中存放 Term 結構)
    ChainNode<T>* link; //指向下一個節點的指標
};
//==========================================


//=====template <class T> class ChainIterator=====
template <class T>
class ChainIterator {
public:
    ChainIterator(ChainNode<T>* startNode = NULL) {
        current = startNode;
    }

    //取得目前節點的資料或位址
    T& operator*() const { return current->data; }
    T* operator->() const { return &current->data; }

    //移動到下一個節點並回傳自己
    ChainIterator& operator++() {
        current = current->link;
        return *this;
    }

    //先保存原位置 移動後回傳舊位置
    ChainIterator operator++(int) {
        ChainIterator old = *this;
        current = current->link;
        return old;
    }

    //比較兩個迭代器是否指向同一個節點
    bool operator!=(const ChainIterator right) const {
        return current != right.current;
    }
    bool operator==(const ChainIterator right) const {
        return current == right.current;
    }

    //判斷指標是否為空
    operator bool() const {
        return current != NULL;
    }

private:
    ChainNode<T>* current; //目前迭代器所在的節點位置
};

//==========================================

//=====template <class T> class Chain======
template <class T>
class Chain {
public:
    typedef ChainIterator<T> iterator; //定義迭代器型別別名

    Chain() : first(NULL), last(NULL) {}

    // 解構子
    ~Chain() {
        ChainNode<T>* next;
        while (first != NULL) {
            next = first->link;
            delete first;
            first = next;
        }
    }

    //從串列尾端新增節點
    void InsertBack(const T& e) {
        ChainNode<T>* newNode = new ChainNode<T>(e, NULL);
        if (first == NULL) {
            first = last = newNode;
        } else {
            last->link = newNode;
            last = newNode;
        }
    }

    iterator Begin() const { return iterator(first); } //回傳第一個資料節點
    iterator End() const { return iterator(NULL); }    //單向串列結尾為 NULL

private:
    ChainNode<T>* first; //指向首節點
    ChainNode<T>* last;  //指向尾節點
};
//==========================================

//CircularListWithHeader<T>
//==========================================
template <class T>
class CircularListWithHeader {
    template <class U> friend class Polynomial;
public:
    typedef ChainIterator<T> iterator;

    //建構子 配置一個標頭節點 (head) 並讓它自己指向自己形成空環狀串列
    CircularListWithHeader() {
        head = GetNode();
        head->link = head;
        last = head;
    }

    //解構子 歸還所有資料節點至 av list最後再歸還 head 節點
    ~CircularListWithHeader() {
        Clear();
        RetNode(head);
    }

    //設定標頭節點內部資料 例如將 exp 設為 -1
    void SetHeaderData(const T& e) {
        head->data = e;
    }

    //向可用空間串列 av 取得節點 若 av 為空才向系統 new 新記憶體
    static ChainNode<T>* GetNode() {
        ChainNode<T>* x;
        if (av != NULL) {
            x = av;
            av = av->link;
            x->link = NULL;
        } else {
            x = new ChainNode<T>();
        }
        return x;
    }

    //將單一節點歸還至可用空間串列 av 的最前端
    static void RetNode(ChainNode<T>*& x) {
        if (x != NULL) {
            x->link = av;
            av = x;
            x = NULL;
        }
    }

    //O(1) 時間清空整條環狀串列 直接將整段資料節點接上 av list (保留 head)
    void Clear() {
        if (head->link != head) {
            last->link = av;       // 尾節點接上原本的 av 開頭
            av = head->link;       // av 指向第一個資料節點
            head->link = head;     // head 重新指向自己
            last = head;
        }
    }

    //在環狀串列尾端插入新節點 並維持 last->link 指向 head
    void InsertBack(const T& e) {
        ChainNode<T>* newNode = GetNode();
        newNode->data = e;
        newNode->link = head;
        last->link = newNode;
        last = newNode;
    }

    //計算有效資料節點個數 (從 head->link 走到再次遇見 head 為止)
    int Size() const {
        int count = 0;
        for (ChainNode<T>* curr = head->link; curr != head; curr = curr->link) {
            count++;
        }
        return count;
    }

    iterator Begin() const { return iterator(head->link); } // 第一個有效項
    iterator End() const { return iterator(head); }         // 繞一圈回到 head 即結束

    //結束程式前delete 掉 av list 中暫存的所有記憶體
    static void FreeAvailableList() {
        while (av != NULL) {
            ChainNode<T>* temp = av;
            av = av->link;
            delete temp;
        }
    }

private:
    ChainNode<T>* head;             //標頭節點
    ChainNode<T>* last;             //指向最後一個節點，方便 O(1) 尾端插入與回收
    static ChainNode<T>* av;        //靜態可用空間串列指標
};

//初始化靜態成員變數 av
template <class T>
ChainNode<T>* CircularListWithHeader<T>::av = NULL;


//=====Term的結構與 Polynomial類別======
template <class T>
struct Term {
    T coef;  //係數
    int exp; //指數
    //設定係數與指數並回傳
    Term Set(T c, int e) {
        coef = c;
        exp = e;
        return *this;
    }
};

template <class T>
class Polynomial {
public:
    // 預設建構子
    Polynomial() {
        poly.head->data.exp = -1;
    }

    //(c) 複製建構子(copy)
    Polynomial(const Polynomial<T>& a) {
        poly.head->data.exp = -1;
        ChainIterator< Term<T> > ai = a.poly.Begin();
        ChainIterator< Term<T> > aEnd = a.poly.End();
        while (ai != aEnd) {
            poly.InsertBack(*ai);
            ai++;
        }
    }

    //(d) 指定運算子
    const Polynomial<T>& operator=(const Polynomial<T>& a) {
        if (this != &a) { 
            poly.Clear();
            poly.head->data.exp = -1;
            ChainIterator< Term<T> > ai = a.poly.Begin();
            ChainIterator< Term<T> > aEnd = a.poly.End();
            while (ai != aEnd) {
                poly.InsertBack(*ai);
                ai++;
            }
        }
        return *this;
    }

    //(e) 解構子
    ~Polynomial() {}

    //(f) 做 *this+b
    Polynomial<T> operator+(const Polynomial<T>& b) const {
        Term<T> temp;
        ChainIterator< Term<T> > ai = poly.Begin();
        ChainIterator< Term<T> > bi = b.poly.Begin();
        Polynomial<T> c;

        while (1) {
            int expA = ai->exp;
            int expB = bi->exp;
            if (expA == expB) {
                if (expA == -1) return c; // 兩者同時回到標頭節點，代表全部處理完畢
                T sum = ai->coef + bi->coef;
                if (sum != 0) {           // 係數相加不為 0 才放入結果多項式
                    c.poly.InsertBack(temp.Set(sum, expA));
                }
                ai++;
                bi++;
            } else if (expA < expB) {     // b 的指數較大，先放入 b 的項
                c.poly.InsertBack(temp.Set(bi->coef, expB));
                bi++;
            } else {                      // *this 的指數較大，先放入 *this 的項
                c.poly.InsertBack(temp.Set(ai->coef, expA));
                ai++;
            }
        }
    }

    // (g) 做 *this-b 
    Polynomial<T> operator-(const Polynomial<T>& b) const {
        Term<T> temp;
        ChainIterator< Term<T> > ai = poly.Begin();
        ChainIterator< Term<T> > bi = b.poly.Begin();
        Polynomial<T> c;

        while (1) {
            int expA = ai->exp;
            int expB = bi->exp;
            if (expA == expB) {
                if (expA == -1) return c; // 兩者同時回到標頭節點
                T diff = ai->coef - bi->coef;
                if (diff != 0) {
                    c.poly.InsertBack(temp.Set(diff, expA));
                }
                ai++;
                bi++;
            } else if (expA < expB) {
                c.poly.InsertBack(temp.Set(-(bi->coef), expB));
                bi++;
            } else {
                c.poly.InsertBack(temp.Set(ai->coef, expA));
                ai++;
            }
        }
    }

    // (h) 做 *this * b (相乘)
    Polynomial<T> operator*(const Polynomial<T>& b) const {
        Polynomial<T> c;
        Term<T> temp;
        ChainIterator< Term<T> > ai = poly.Begin();
        ChainIterator< Term<T> > aEnd = poly.End();
        ChainIterator< Term<T> > bEnd = b.poly.End();

        while (ai != aEnd) {
            Polynomial<T> partial; //暫存 *this 的單一項乘上整個 b 的結果
            ChainIterator< Term<T> > bi = b.poly.Begin();
            while (bi != bEnd) {
                T prodCoef = ai->coef * bi->coef;
                int prodExp = ai->exp + bi->exp;
                if (prodCoef != 0) {
                    partial.poly.InsertBack(temp.Set(prodCoef, prodExp));
                }
                bi++;
            }
            c = c + partial; //累加並維持指數遞減順序
            ai++;
        }
        return c;
    }

    //(i) 代入 x 求值(Evaluate)
    float Evaluate(float x) const {
        float ans = 0.0f;
        ChainIterator< Term<T> > ai = poly.Begin();
        ChainIterator< Term<T> > aEnd = poly.End();
        while (ai != aEnd) {
            ans += ai->coef * pow(x, ai->exp);
            ai++;
        }
        return ans;
    }

    //(a) Input operator >>
    friend istream& operator>>(istream& is, Polynomial<T>& x) {
        x.poly.Clear();
        Term<T> headerTerm;
        headerTerm.Set(0, -1);
        x.poly.SetHeaderData(headerTerm);

        int n;
        if (!(is >> n)) return is;

        Term<T> temp;
        for (int i = 0; i < n; i++) {
            T c;
            int e;
            is >> c >> e;
            if (c != 0) { // 過濾係數為 0 的無效項
                x.poly.InsertBack(temp.Set(c, e));
            }
        }
        return is;
    }

    // (b) Output operator <<
    friend ostream& operator<<(ostream& os, const Polynomial<T>& x) {
        // 若無任何非零項，直接輸出 0
        if (x.poly.Size() == 0) {
            os << "0";
            return os;
        }

        ChainIterator< Term<T> > xi = x.poly.Begin();
        ChainIterator< Term<T> > xEnd = x.poly.End();
        bool isFirst = true;

        while (xi != xEnd) {
            T c = xi->coef;
            int e = xi->exp;

            //處理正負號顯示 (依正負印出 " + " 或 " - ")
            if (isFirst) {
                if (c < 0) os << "-";
            } else {
                if (c > 0) os << " + ";
                else os << " - ";
            }

            T absC = (c < 0) ? -c : c; //取係數絕對值搭配前面的符號輸出

            //依指數高到低決定輸出格式
            if (e == 0) {	//常數 
                os << absC;
            } else if (e == 1) {	//一次項 
                if (absC == 1) os << "X";
                else os << absC << "X";
            } else {
                if (absC == 1) os << "X^" << e;	//高於一次項 
                else os << absC << "X^" << e;
            }

            isFirst = false;
            xi++;
        }
        return os;
    }

private:
    CircularListWithHeader< Term<T> > poly;	//帶有標頭節點的環狀串列
};

// ==========================================


int main() {
    Polynomial<int> p1, p2;

    cout<<"=== 請輸入多項式 P1 (格式: 項數n c1 e1 c2 e2 ...) ===\n";
    cout<<"範例: 3 4 5 -2 2 7 0  (代表 4X^5 - 2X^2 + 7)\nP1=  ";
    cin>>p1;

    cout<<"\n=== 請輸入多項式 P2 (格式: 項數n c1 e1 c2 e2 ...) ===\n";
    cout<<"範例: 3 -4 5 5 2 3 1  (代表 -4X^5 + 5X^2 + 3X)\nP2=  ";
    cin>>p2;

    cout<<"\n-----------------------------------"<<endl;
    cout<<"P1 = " << p1 << endl;
    cout<<"P2 = " << p2 << endl;
    cout<<"-----------------------------------"<<endl;

    int choice;
    do {
        cout<<"\n==============================\n請選擇要執行的項目：\n";
        cout<<"1. 多項式相加 (P1 + P2)\n";
        cout<<"2. 多項式相減 (P1 - P2)\n";
        cout<<"3. 多項式相乘 (P1 * P2)\n";
        cout<<"4. 代入 x 計算值 (Evaluate)\n";
        cout<<"0. 結束程式\n";
        cout<<"請輸入選項 (0-4): ";
        cin>>choice;

        switch (choice) {
            case 1: {
                Polynomial<int> sum = p1 + p2;
                cout << "\n>>> P1 + P2 = " << sum << "\n";
                break;
            }
            case 2: {
                Polynomial<int> diff = p1 - p2;
                cout << "\n>>> P1 - P2 = " << diff << "\n";
                break;
            }
            case 3: {
                Polynomial<int> prod = p1 * p2;
                cout << "\n>>> P1 * P2 = " << prod << "\n";
                break;
            }
            case 4: {
                float x;
                cout << "\n請輸入要代入的 x 值: ";
                cin >> x;
                cout << "P1(" << x << ") = " << p1.Evaluate(x) << "\n";
                cout << "P2(" << x << ") = " << p2.Evaluate(x) << "\n";
                break;
            }
            case 0:
                cout << "\n程式已結束。\n";
                break;
            default:
                cout << "\n無效的選項，請重新選擇\n";
                break;
        }
    } while (choice != 0);

    //釋放所有節點的記憶體
    CircularListWithHeader< Term<int> >::FreeAvailableList();
    return 0;
}
```

## 效能分析

|         運算or函式         |   時間複雜度(Time)   | 空間複雜度(Space)  |                     說明                       |
| ------------------------- | -------------------- | ---------------- | ---------------------------------------------- |
| GetNode() / RetNode()     | $$O(1)$$             | $$O(1)$$         | 直接對可用空間串列 av 前端進行指標操作            |
| Clear()                   | $$O(1)$$             | $$O(1)$$         | 透過 last 與 head 指標一次將整條環狀串列接回 av   |
| operator=                 | $$O(n)$$             | $$O(n)$$         | 需走訪並逐一複製來源多項式的 $n$ 個節點           |
| operator+ / operator-     | $$O(m+n)$$           | $$O(m+n)$$       | $m, n$ 分別為兩多項式的非零項個數，各走訪一輪     |
| operator*                 | $O(m * n * (m+n))$   | $$O(m * n)$$     | $m$ 項分別乘上 $n$ 項產生部分多項式並進行累加合併 |
| Evaluate()                | $O(n \log E)$        | $O(1)$           | $E$ 為最大指數，取決於標準函式庫 pow 計算複雜度   |
| operator>>                | $O(n)$               | $O(n)$           | 依序讀取 $n$ 組係數與指數並配置節點              |
| operator<<                | $O(n)$               | $O(1)$           | 使用迭代器走訪環狀串列一圈印出所有非零項          |

## 測試與驗證

### 測試案例

| 測試案例  | 輸入多項式p1 | 輸入多項式p2| x為多少 |     P1+P2輸出    |     P1-P2輸出      |     P1*P2輸出    |    Eval()輸出    |
|----------|--------------|-----------|---------|-----------------|--------------------|------------------|------------------|
| 測試一   | 2 3 2 1 0     | 2 2 1 3 0  | 2       | 3X^2+2X+4      | 3X^2-2X-2           | p1=14,p2=7       | P1=13, P2=7       |
| 測試二   | 2 1 3 -1 1    | 2 -1 3 1 1 | 3       | 0              | 2X^3-2X             | -X^6 + 2X^4 - X^2| P1=24, P2=-24     |
| 測試三   | 1 2 1         | 2 1 3 2 0  | 1       | X^3+2X+2       | -X^3+2X-2           | 2X^4+4X          | p1=2, p2=-3        |
| 測試四   | 3 3 2 2 1 1 0 | 1 2 1      | 0       | 3X^2+4X+1      | 3X^2+1              | 6X^3+4X^2+2X     | p1=1, p2=0         |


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


