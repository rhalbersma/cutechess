// An extension for the tests. The game is Nim with one heap: a side takes 1, 2 or 3
// stones, and who takes the last one wins. With "misere" that side loses.
//
// Usage:
//   nim referee             the referee
//   nim fragile             the referee, which stops after each position
//   nim bridge COMMAND...   a UCI engine with COMMAND as its name, which is its answer to each position too

#include <iostream>
#include <sstream>
#include <string>

namespace {

void answerPosition(std::istream& in, bool misere)
{
	std::string word;
	std::string turn("white");
	int heap = 10;

	in >> word;
	if (word == "fen" && !(in >> heap >> turn))
	{
		std::cout << "error no such position" << std::endl;
		return;
	}
	in >> word;
	while (in >> word)
	{
		const int count = word.size() == 1 ? word[0] - '0' : 0;
		if (count < 1 || count > 3 || count > heap)
		{
			std::cout << "illegal " << word << std::endl;
			return;
		}
		heap -= count;
		turn = turn == "white" ? "black" : "white";
	}

	std::cout << "position " << heap << ' ' << turn << "\nturn " << turn << "\nsomething new\nmoves";
	for (int i = 1; i <= 3 && i <= heap; i++)
		std::cout << ' ' << i << '=' << i << 'x';
	if (heap > 0)
		std::cout << "\nresult none" << std::endl;
	else
		std::cout << "\nresult " << ((turn == "white") == misere ? "white" : "black")
			  << " last stone" << std::endl;
}

void referee(bool stops)
{
	std::string line;
	bool misere = false;
	while (std::getline(std::cin, line))
	{
		std::istringstream in(line);
		std::string word;
		in >> word;
		if (word == "referee")
			std::cout << "id name Nim\nvariant nim heap standard\nvariant nim-misere\nrefereeok" << std::endl;
		else if (word == "variant")
		{
			in >> word;
			misere = word == "nim-misere";
			std::cout << "board 1 10\ntag Stones 10 in all\nstartpos 10 white" << std::endl;
		}
		else if (word == "position")
		{
			answerPosition(in, misere);
			if (stops)
				return;
		}
		else if (word == "quit")
			return;
	}
}

void bridge(int argc, char* argv[])
{
	if (argc < 3)
	{
		std::cout << "info string no engine" << std::endl;
		return;
	}

	std::string line;
	while (std::getline(std::cin, line))
	{
		if (line == "uci")
		{
			std::cout << "id name";
			for (int i = 2; i < argc; i++)
				std::cout << ' ' << argv[i];
			std::cout << "\noption name UCI_Variant type combo default nim var nim var nim-misere\nuciok" << std::endl;
		}
		else if (line.rfind("go", 0) == 0)
			std::cout << "bestmove " << argv[2] << std::endl;
		else if (line == "isready")
			std::cout << "readyok" << std::endl;
		else if (line == "quit")
			return;
	}
}

} // anonymous namespace

int main(int argc, char* argv[])
{
	if (argc > 1 && std::string(argv[1]) == "referee")
		referee(false);
	else if (argc > 1 && std::string(argv[1]) == "fragile")
		referee(true);
	else
		bridge(argc, argv);
	return 0;
}
