#include "../header/accountList.hpp"
#include "../header/txtSave.hpp"
#include "../header/csvSave.hpp"
#include <typeinfo>
#include <vector>
using namespace std;

AccountList *AccountList::AccountList_ = 0;
 
AccountList::AccountList (UserInfo* object1, UserInfo* Object2) { // we assume that a file named UserInfo.csv and UserInfo.txt exist, they may be empty to show a new database
// call Chloe's class to read the database file
 // NOTE: whenever a new file save type is added it must be included in the constructor and as a pushback here
	rOne = object1;
  	rTwo = Object2;

  	vector<vector<string>> v = object1->ReadList();
	if (v.size() < 6 || v.at(0).empty()) return;

	for (size_t j = 0; j < v.at(0).size(); ++j) {
		if (v.at(1).size() <= j || v.at(2).size() <= j || v.at(3).size() <= j || v.at(4).size() <= j) {
			continue;
		}
		if((v.at(0)).at(j) == "c") {
        		CheckingAccountProxy* temp = new CheckingAccountProxy(
				stod((v.at(3)).at(j)),
				stoi((v.at(1)).at(j)),
				(v.at(2)).at(j),
				stod((v.at(4)).at(j))
			);
        		database->emplace( stoi((v.at(1)).at(j)), temp );
      		}
		else {
			if (v.at(5).size() <= j) {
				continue;
			}
		        SavingAccountProxy* Temp = new SavingAccountProxy (
				stod((v.at(3)).at(j)),
				stoi((v.at(1)).at(j)),
				(v.at(2)).at(j),
				stoi((v.at(5)).at(j)),
				stod((v.at(4)).at(j))
			);
		        database->emplace( stoi((v.at(1)).at(j)), Temp );
      		}
	}
}

AccountList::~AccountList() { //TODO Get this working suffering out of range
// call Chloe's class to write the account data to the database file

	for (auto& entry : *database) {
		Account* x = entry.second;
		if (x == nullptr) continue;

		if (x->whatType() == 'c'){
			CheckingAccountProxy* y = dynamic_cast<CheckingAccountProxy*>(x);
			if (y != nullptr) {
				rOne->SaveInfo("c",y->getID(), y->getPassword(), y->getBalance(), y->getMonthlyHomeRent());         
				rTwo->SaveInfo("c",y->getID(), y->getPassword(), y->getBalance(), y->getMonthlyHomeRent());
			}
		}
		if (x->whatType() == 's'){
			SavingAccountProxy* z = dynamic_cast<SavingAccountProxy*>(x);
			if (z != nullptr) {
				rOne->SaveInfo("s",z->getID(), z->getPassword(), z->getBalance(),z->getStockPrice(), z->getStockNum() );
				rTwo->SaveInfo("s",z->getID(), z->getPassword(), z->getBalance(),z->getStockPrice(), z->getStockNum() );
			}
		}
		delete x;
	}

	database->clear();
	delete database;
	database = nullptr;

	rOne->PrintList();
	rTwo->PrintList();
	AccountList_ = nullptr;
}


AccountList* AccountList::GetInstance(UserInfo* one, UserInfo* two) {
// check to see if an accountlist exists, if so return it 
	if (AccountList_==nullptr) AccountList_ = new AccountList(one,two);
	return AccountList_;
// if it doesnt exist create the object by calling the constructor
// return the pointer of the object you just created
}

void AccountList::interface() {
	char temp = '4';
	while (temp != '3') {
		std::cout << "Welcome to the financial planning and stock management account access tool" << endl
			  << "to access administrator functions enter '1'," << endl
			  << "to log in to a user account enter '2'" << endl
			  << "to quit the program enter '3' " << endl;
		std::cin >> temp;
		if (temp == '1') adminMenu();
		if (temp == '2') logIn();
	}
	// final saves to the file calling chloe's strategy classes
	delete this;
	return;
	
}

void AccountList::createAccount () {
	std::string pass = "";
	double value = 0.0;
	// request new password
	std::cout << "Assign a password"<<endl;
	std::cin >> pass;
	std::cout <<"The password to be assigned is "<< pass << endl; 
	// generate a unique ID
	int ID = 1;
	for (auto const& entry : *database) {
		if (entry.first >= ID) ID = entry.first + 1;
	}

	std::cout << "account ID generated: " << ID << endl;
	// specify initial deposit
	std::cout << "specify initial deposit amount" << endl;
	std::cin >> value;
	std::cout << "the account will be initialized with an inital balance of " << value << endl;
	// assign a type for the account
	std::cout << "specify account type: 'c' for checking and 's' for savings "<< endl;
	char flag = ' ';
	cin >> flag;
	// create an account object
	// fit the pointer into the map
	if (flag != 'c' && flag != 's'){
		cout << "Account type invalid, terminating" << endl; return;
	}
	if (flag == 'c') {
		// construct and store a checking account object
		CheckingAccountProxy* toAdd = new CheckingAccountProxy(value,ID,pass,0);
		database->emplace(ID, toAdd);
		return;
	}
	// construct and store a saving account object
	SavingAccountProxy* toadd = new SavingAccountProxy(value,ID,pass,0,0);
	database->emplace(ID, toadd);
	return;
}

void AccountList::deleteAccount () {
	int ID = 0;
	// search for id, report an error if it doesn't exist 
	std::cout << "specify account ID to remove" << endl;
	cin >> ID;
	auto it = database->find(ID);
	if (it == database->end()) {
		std::cout<< "account not found, terminating operation" << endl;
		return;
	}

	delete it->second;
	database->erase(it);
	return;
}
int AccountList::size(){
	return static_cast<int>(database->size());
}

// a helper function to let people search the list
Account* AccountList::traverseDatabase (int ID) {  // Final implementation will return an account*
	auto it = database->find(ID);
	if (it == database->end()) return nullptr;
	return it->second;
}

void AccountList::logIn() {
	int ID = 0;
	string pass = "";
	// prompt ID
	std::cout << "Enter ID" << endl;
	std:: cin >> ID;
	// scan list for ID returning null on a fail to find and print "account not found"
	userPointer = traverseDatabase(ID);
	// compare Password returning the account pointer on a match and null on a mismatch, in the fail case print "password incorrect" 
	if (userPointer == nullptr) {std::cout<<"account not found, terminating"<<endl; return;}
	// prompt  Password
	std::cout << "Enter Password" << endl;
	std::cin >> pass;
	if (userPointer->getPassword() != pass) {std::cout << "password invalid, terminating"<<endl; return;}
	userPointer->Menu();
	userPointer = nullptr;
}

void AccountList::adminMenu() {
	
	std::string Temp = "";
	// verify admin status with an admin password
	std::cout << "Verify administrator status" << endl;
	std::cin >> Temp;
	if (Temp != adminAccess) {cout << "Verification failed, terminating operation"<<endl; return;}		
	char temp;
	std::cout << "1 to remove an account. 2 to create an account, any other character to exit admin"<< endl;
	cin >> temp;
	if (temp == '1') deleteAccount();
	if (temp == '2') createAccount();
	return;

}
