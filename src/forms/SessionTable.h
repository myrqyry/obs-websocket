// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStyle>
#include <QTableWidget>

#include <map>
#include <memory>
#include <set>

class SessionTable {
	using Handle = std::weak_ptr<void>;
	using HandleLess = std::owner_less<Handle>;
	QTableWidget *table;
	std::map<Handle, QTableWidgetItem *, HandleLess> rows;

	static QString Duration(qint64 now, uint64_t connectedAt)
	{
		const uint64_t seconds = now >= 0 && uint64_t(now) >= connectedAt ? uint64_t(now) - connectedAt : 0;
		return QStringLiteral("%1:%2:%3")
			.arg(seconds / 3600, 2, 10, QLatin1Char('0'))
			.arg(seconds / 60 % 60, 2, 10, QLatin1Char('0'))
			.arg(seconds % 60, 2, 10, QLatin1Char('0'));
	}

	template<class Kick> QTableWidgetItem *AddRow(const Handle &handle, const QString &kickText, Kick kick)
	{
		const int row = table->rowCount();
		table->insertRow(row);
		for (int column = 0; column < 3; ++column)
			table->setItem(row, column, new QTableWidgetItem);
		auto *identified = new QLabel(table);
		identified->setAlignment(Qt::AlignCenter);
		table->setCellWidget(row, 3, identified);

		auto *container = new QWidget(table);
		auto *layout = new QHBoxLayout(container);
		auto *button = new QPushButton(kickText, container);
		layout->addWidget(button);
		layout->setAlignment(Qt::AlignCenter);
		layout->setContentsMargins(0, 0, 0, 0);
		table->setCellWidget(row, 4, container);
		QObject::connect(button, &QPushButton::clicked, button, [handle, kick] { kick(handle); });
		return table->item(row, 0);
	}

	static void SetText(QTableWidgetItem *item, const QString &text)
	{
		if (item->text() != text)
			item->setText(text);
	}

public:
	explicit SessionTable(QTableWidget *table) : table(table) {}

	template<class Sessions, class Kick>
	void Refresh(const Sessions &sessions, qint64 now, const QString &kickText, Kick kick)
	{
		std::set<Handle, HandleLess> present;
		for (const auto &session : sessions)
			present.insert(session.hdl);
		for (auto it = rows.begin(); it != rows.end();) {
			if (present.count(it->first)) {
				++it;
				continue;
			}
			const int row = it->second->row();
			it = rows.erase(it);
			table->removeRow(row);
		}

		for (const auto &session : sessions) {
			auto it = rows.find(session.hdl);
			if (it == rows.end())
				it = rows.emplace(session.hdl, AddRow(session.hdl, kickText, kick)).first;
			const int row = it->second->row();
			SetText(it->second, QString::fromStdString(session.remoteAddress));
			SetText(table->item(row, 1), Duration(now, session.connectedAt));
			SetText(table->item(row, 2),
				QStringLiteral("%1/%2").arg(session.incomingMessages).arg(session.outgoingMessages));
			auto *identified = static_cast<QLabel *>(table->cellWidget(row, 3));
			if (!identified->property("identified").isValid() ||
			    identified->property("identified").toBool() != session.isIdentified) {
				identified->setProperty("identified", session.isIdentified);
				const auto icon = session.isIdentified ? QStyle::SP_DialogOkButton :
									 QStyle::SP_DialogCancelButton;
				identified->setPixmap(table->style()->standardIcon(icon).pixmap(QSize(25, 25)));
			}
		}
	}
};
