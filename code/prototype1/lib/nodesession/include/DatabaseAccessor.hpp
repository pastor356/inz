#pragma once
#include <vector>
#include "IDataAccessor.hpp"
#include "SQLiteCpp/SQLiteCpp.h"
#include "SQLiteCpp/Database.h"
#include "SQLiteCpp/Statement.h"

/*

CREATE TABLE topics (
	topic TEXT NOT NULL PRIMARY KEY
);

sqlite> .schema usr
CREATE TABLE usr (
    login    TEXT    NOT NULL PRIMARY KEY,
    password TEXT    NOT NULL,
    secret   TEXT    NOT NULL,
    rights   INTEGER NOT NULL CHECK (rights BETWEEN 1 AND 3),
    topic    TEXT    REFERENCES topics(topic) ON DELETE SET NULL
);
*/

class DatabaseAccessor: public IDataAccessor {
	mutable SQLite::Database dbase;

	mutable SQLite::Statement authorizeQuery; 
	SQLite::Statement createUserQuery;
	mutable SQLite::Statement getTopicsQuery;
	SQLite::Statement addTopicQuery;
	mutable SQLite::Statement getUserQuery;

	enum class DataPos: size_t {
		LOGIN = 0,
		PASSWORD = 1,
		SECRET = 2,
		RIGHTS = 3,
		TOPIC = 4
	};

	static SQLite::Database openAndInit(const std::string& path);

public:
	DatabaseAccessor(std::string const& dbFilename);

	IDataAccessor::AccessorStatus authorize(UserAuth const& auth) const override;
	IDataAccessor::AccessorStatus createUser(UserAuth const& auth) override;
	UserAuth getUser(std::string const& login) const override;

	void getTopics(TopicSet& topicSet) const override;
	void addTopic(std::string const& topic) override;


	~DatabaseAccessor() = default;
};
