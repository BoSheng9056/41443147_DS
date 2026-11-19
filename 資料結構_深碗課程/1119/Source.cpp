#include <iostream>
using namespace std;

template<class T>
class Chain;

template<class T>
class ChainNode {
	friend class Chain<T>;

public:
	ChainNode() : link(nullptr) {}

	ChainNode(const T& data, ChainNode<T>* link = nullptr) {
		this->data = data;
		this->link = link;
	}

private:
	T data;
	ChainNode<T>* link;
};

template<class T>
class Chain {
public:
	Chain() : first(nullptr) {}
	~Chain();

	bool IsEmpty() const { return first == nullptr; }
	T& Top() const;
	void Push(const T& item);
	void Pop();
	void Display() const;

private:
	ChainNode<T>* first;
};

template<class T>
Chain<T>::~Chain() {
	while (first != nullptr) {
		ChainNode<T>* nextNode = first->link;
		delete first;
		first = nextNode;
	}
}

template<class T>
void Chain<T>::Push(const T& item) {
	first = new ChainNode<T>(item, first);
}

template<class T>
void Chain<T>::Pop() {
	if (IsEmpty()) {
		cout << "Stack is empty\n";
		return;
	}
	ChainNode<T>* delNode = first;
	first = first->link;
	delete delNode;
}

template<class T>
inline T& Chain<T>::Top() const {
	if (IsEmpty()) {
		throw "Stack is empty";
	}
	return first->data;
}

template<class T>
void Chain<T>::Display() const {
	if (IsEmpty()) {
		cout << "Stack is empty\n";
		return;
	}
	ChainNode<T>* curr = first;
	while (curr != nullptr) {
		cout << curr->data << " ";
		curr = curr->link;
	}
	cout << "\n";
}

int main() {
	Chain<int> s;
	int ans, val;

	while (true) {
		cout << "===== Stack Menu =====";
		cout << "\n1.Push\n" << "2.Pop\n" << "3.Top\n" << "4.IsEmpty\n" << "5.Display\n" << "0.Exit\n" << "Choice: ";
		cin >> ans;

		switch (ans) {
		case 1: {
			cin >> val;
			s.Push(val);
			break;
		}
		case 2: {
			s.Pop();
			break;
		}
		case 3: {
			if (!s.IsEmpty()) {
				cout << s.Top() << "\n";
			}
			else {
				cout << "Stack is empty\n";
			}
			break;
		}
		case 4: {
			cout << (s.IsEmpty() ? "True" : "False") << "\n";
			break;
		}
		case 5: {
			s.Display();
			break;
		}
		case 0: {
			return 0;
		}
		}
	}
}