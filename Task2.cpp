#include <fstream>
#include <iostream>
#include <string>
using namespace std;

struct Banknote {
	int value;
	int available;
};

string readFile(const string& fileName) {
	ifstream file(fileName.c_str());
	string text, line;

	while (getline(file, line)) {
		text += line;
	}

	return text;
}

int readNumberAfterKey(const string& text, const string& key) {
	int pos = text.find("\"" + key + "\"");
	pos = text.find(":", pos);
	pos++;

	while (pos < (int)text.size() && !isdigit(text[pos])) {
		pos++;
	}

	int number = 0;
	while (pos < (int)text.size() && isdigit(text[pos])) {
		number = number * 10 + (text[pos] - '0');
		pos++;
	}

	return number;
}

string readStringAfterKey(const string& text, const string& key) {
	int pos = text.find("\"" + key + "\"");
	pos = text.find(":", pos);
	pos = text.find("\"", pos) + 1;

	string result;
	while (pos < (int)text.size() && text[pos] != '"') {
		result += text[pos];
		pos++;
	}

	return result;
}

int readWallet(const string& text, Banknote* wallet) {
	int pos = text.find("\"wallet\"");
	pos = text.find("[", pos) + 1;

	int count = 0;

	while (pos < (int)text.size()) {
		while (pos < (int)text.size() && text[pos] != '[' && text[pos] != ']') {
			pos++;
		}

		if (text[pos] == ']') {
			break;
		}

		pos++;

		while (pos < (int)text.size() && !isdigit(text[pos])) pos++;

		int value = 0;
		while (pos < (int)text.size() && isdigit(text[pos])) {
			value = value * 10 + (text[pos] - '0');
			pos++;
		}

		while (pos < (int)text.size() && !isdigit(text[pos])) pos++;

		int available = 0;
		while (pos < (int)text.size() && isdigit(text[pos])) {
			available = available * 10 + (text[pos] - '0');
			pos++;
		}

		wallet[count].value = value;
		wallet[count].available = available;
		count++;

		while (pos < (int)text.size() && text[pos] != ']') {
			pos++;
		}

		pos++;
	}

	return count;
}

void sortWalletByValue(Banknote* wallet, int walletSize) {
	for (int i = 0; i < walletSize - 1; i++) {
		for (int j = 0; j < walletSize - i - 1; j++) {
			if (wallet[j].value > wallet[j + 1].value) {
				Banknote temp = wallet[j];
				wallet[j] = wallet[j + 1];
				wallet[j + 1] = temp;
			}
		}
	}
}

bool findSetWithLimits(
	Banknote* wallet,
	int walletSize,
	int amount,
	int* minCount,
	int* maxCount,
	int* result
) {
	int baseSum = 0;

	for (int i = 0; i < walletSize; i++) {
		result[i] = minCount[i];
		baseSum += wallet[i].value * minCount[i];

		if (minCount[i] > maxCount[i]) {
			return false;
		}
	}

	if (baseSum > amount) {
		return false;
	}

	int remainingAmount = amount - baseSum;

	bool* possible = new bool[remainingAmount + 1];
	int* previousSum = new int[remainingAmount + 1];
	int* usedBanknoteIndex = new int[remainingAmount + 1];
	int* usedBanknoteCount = new int[remainingAmount + 1];

	for (int i = 0; i <= remainingAmount; i++) {
		possible[i] = false;
		previousSum[i] = -1;
		usedBanknoteIndex[i] = -1;
		usedBanknoteCount[i] = 0;
	}

	possible[0] = true;

	for (int i = 0; i < walletSize; i++) {
		int canUse = maxCount[i] - minCount[i];

		int part = 1;
		while (canUse > 0) {
			int take = part;
			if (take > canUse) take = canUse;

			int partSum = wallet[i].value * take;

			for (int sum = remainingAmount - partSum; sum >= 0; sum--) {
				if (possible[sum] && !possible[sum + partSum]) {
					possible[sum + partSum] = true;
					previousSum[sum + partSum] = sum;
					usedBanknoteIndex[sum + partSum] = i;
					usedBanknoteCount[sum + partSum] = take;
				}
			}

			canUse -= take;
			part *= 2;
		}
	}

	if (!possible[remainingAmount]) {
		delete[] possible;
		delete[] previousSum;
		delete[] usedBanknoteIndex;
		delete[] usedBanknoteCount;
		return false;
	}

	int currentSum = remainingAmount;

	while (currentSum > 0) {
		int index = usedBanknoteIndex[currentSum];
		result[index] += usedBanknoteCount[currentSum];
		currentSum = previousSum[currentSum];
	}

	delete[] possible;
	delete[] previousSum;
	delete[] usedBanknoteIndex;
	delete[] usedBanknoteCount;

	return true;
}

bool solveMaxStrategy(Banknote* wallet, int walletSize, int amount, int* result) {
	int* minCount = new int[walletSize];
	int* maxCount = new int[walletSize];

	for (int i = 0; i < walletSize; i++) {
		minCount[i] = 0;
		maxCount[i] = wallet[i].available;
	}

	int seniorIndex = walletSize - 1;
	int maxSeniorCount = amount / wallet[seniorIndex].value;

	if (maxSeniorCount > wallet[seniorIndex].available) {
		maxSeniorCount = wallet[seniorIndex].available;
	}

	for (int count = maxSeniorCount; count >= 0; count--) {
		minCount[seniorIndex] = count;
		maxCount[seniorIndex] = count;

		if (findSetWithLimits(wallet, walletSize, amount, minCount, maxCount, result)) {
			delete[] minCount;
			delete[] maxCount;
			return true;
		}
	}

	delete[] minCount;
	delete[] maxCount;
	return false;
}

bool solveMinStrategy(Banknote* wallet, int walletSize, int amount, int* result) {
	int* minCount = new int[walletSize];
	int* maxCount = new int[walletSize];

	for (int i = 0; i < walletSize; i++) {
		minCount[i] = 0;
		maxCount[i] = wallet[i].available;
	}

	int juniorIndex = 0;
	int maxJuniorCount = amount / wallet[juniorIndex].value;

	if (maxJuniorCount > wallet[juniorIndex].available) {
		maxJuniorCount = wallet[juniorIndex].available;
	}

	for (int count = maxJuniorCount; count >= 0; count--) {
		minCount[juniorIndex] = count;
		maxCount[juniorIndex] = count;

		if (findSetWithLimits(wallet, walletSize, amount, minCount, maxCount, result)) {
			delete[] minCount;
			delete[] maxCount;
			return true;
		}
	}

	delete[] minCount;
	delete[] maxCount;
	return false;
}

bool solveUniformStrategy(Banknote* wallet, int walletSize, int amount, int* result) {
	int* minCount = new int[walletSize];
	int* maxCount = new int[walletSize];

	int maxPossibleCount = amount / wallet[0].value;
	if (maxPossibleCount > 5000) maxPossibleCount = 5000;

	for (int difference = 0; difference <= maxPossibleCount; difference++) {
		for (int lower = 0; lower + difference <= maxPossibleCount; lower++) {
			for (int i = 0; i < walletSize; i++) {
				minCount[i] = lower;
				maxCount[i] = lower + difference;

				if (maxCount[i] > wallet[i].available) {
					maxCount[i] = wallet[i].available;
				}
			}

			if (findSetWithLimits(wallet, walletSize, amount, minCount, maxCount, result)) {
				delete[] minCount;
				delete[] maxCount;
				return true;
			}
		}
	}

	delete[] minCount;
	delete[] maxCount;
	return false;
}

void writeOutputFile(const string& fileName, Banknote* wallet, int walletSize, int* result, bool found) {
	ofstream file(fileName.c_str());

	file << "[\n";
	file << "  {\n";
	file << "    \"dispense\": ";

	if (!found) {
		file << "[]\n";
	}
	else {
		file << "[";

		bool first = true;

		for (int i = 0; i < walletSize; i++) {
			if (result[i] > 0) {
				if (!first) {
					file << ", ";
				}

				file << "[" << wallet[i].value << ", " << result[i] << "]";
				first = false;
			}
		}

		file << "]\n";
	}

	file << "  }\n";
	file << "]\n";
}

int main() {
	setlocale(LC_ALL, "ru");
	ifstream input("input.json");
	ofstream output("output.json");
	if (!input) {
		return 1;
	}
	string line;
	while (getline(input, line)) {
		output << line << endl;
	}

	string inputText = readFile("input.json");

	if (inputText.empty()) {
		cout << "Файл не найден\n";
		return 1;
	}
	int amount = readNumberAfterKey(inputText, "amount");
	string strategy = readStringAfterKey(inputText, "strategy");

	Banknote* wallet = new Banknote[5000];
	int walletSize = readWallet(inputText, wallet);

	sortWalletByValue(wallet, walletSize);

	int* result = new int[walletSize];

	for (int i = 0; i < walletSize; i++) {
		result[i] = 0;
	}

	bool found = false;

	if (strategy == "MAX") {
		found = solveMaxStrategy(wallet, walletSize, amount, result);
	}
	else if (strategy == "MIN") {
		found = solveMinStrategy(wallet, walletSize, amount, result);
	}
	else if (strategy == "UNIFORM") {
		found = solveUniformStrategy(wallet, walletSize, amount, result);
	}

	writeOutputFile("output.json", wallet, walletSize, result, found);

	delete[] wallet;
	delete[] result;

	return 0;
}