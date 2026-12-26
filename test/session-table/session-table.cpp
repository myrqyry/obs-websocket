#include "SessionTable.h"
#include <QApplication>
#include <QPointer>
#include <QPushButton>
#include <iostream>
#include <memory>
#include <vector>

struct Session {
	std::weak_ptr<void> hdl;
	std::string remoteAddress;
	uint64_t connectedAt, incomingMessages, outgoingMessages;
	bool isIdentified;
};

int main(int argc, char **argv)
{
	QApplication app(argc, argv);
	QTableWidget table(0, 5);
	SessionTable rows(&table);
	auto a = std::make_shared<int>(1), b = std::make_shared<int>(2), c = std::make_shared<int>(3);
	std::weak_ptr<void> kicked;
	auto kick = [&](std::weak_ptr<void> handle) { kicked = handle; };
	std::vector<Session> sessions{{a, "same-address", 0, 1, 2, false},
				      {b, "same-address", 0, 3, 4, true}};
	int failures = 0;
	auto check = [&](bool ok, const char *name) {
		std::cout << (ok ? "PASS " : "FAIL ") << name << '\n';
		failures += !ok;
	};
	rows.Refresh(sessions, 10, "Kick", kick);
	QPointer<QPushButton> first = table.cellWidget(0, 4)->findChild<QPushButton *>();
	QPointer<QPushButton> second = table.cellWidget(1, 4)->findChild<QPushButton *>();
	table.setCurrentCell(1, 0);
	sessions[1].incomingMessages = 10;
	rows.Refresh(sessions, 11, "Kick", kick);
	check(first && first == table.cellWidget(0, 4)->findChild<QPushButton *>(),
	      "refresh preserves existing kick button");
	check(second && second == table.cellWidget(1, 4)->findChild<QPushButton *>(),
	      "refresh preserves other connection button");
	check(table.currentRow() == 1 && table.item(1, 2)->text() == "10/4", "selection and counters retained");
	sessions.erase(sessions.begin());
	sessions.push_back({c, "same-address", 0, 9, 8, false});
	rows.Refresh(sessions, 90061, "Kick", kick);
	check(table.rowCount() == 2 && second && table.cellWidget(0, 4)->findChild<QPushButton *>() == second,
	      "disconnect removes only departed connection");
	check(table.item(0, 1)->text() == "25:01:01", "duration supports sessions over 24 hours");
	if (auto *button = table.cellWidget(0, 4)->findChild<QPushButton *>())
		button->click();
	check(kicked.lock() == b, "kick uses stable connection identity despite identical addresses");
	rows.Refresh(sessions, -1, "Kick", kick);
	check(table.item(0, 1)->text() == "00:00:00", "clock rollback does not underflow duration");
	sessions.clear();
	rows.Refresh(sessions, 0, "Kick", kick);
	check(table.rowCount() == 0, "all disconnected rows removed");
	return failures != 0;
}
