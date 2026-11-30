#include "DatabaseAccessor.hpp"

SQLite::Database DatabaseAccessor::openAndInit(const std::string& path) {
    SQLite::Database db{path, SQLite::OPEN_READWRITE | SQLite::OPEN_CREATE};
    db.exec("PRAGMA foreign_keys = ON");
    db.exec(R"sql(
        CREATE TABLE IF NOT EXISTS topics (
            topic TEXT NOT NULL PRIMARY KEY
        );
        CREATE TABLE IF NOT EXISTS usr (
            login    TEXT    NOT NULL PRIMARY KEY,
            password TEXT    NOT NULL,
            secret   TEXT    NOT NULL,
            rights   INTEGER NOT NULL CHECK (rights BETWEEN 1 AND 3),
            topic    TEXT    REFERENCES topics(topic) ON DELETE SET NULL
        );
    )sql");
    return db;
}


DatabaseAccessor::DatabaseAccessor(std::string const& dbFilename): dbase(openAndInit(dbFilename)),
      authorizeQuery(dbase,
          "SELECT password, secret, rights, topic "
          "FROM usr WHERE login = ?"),                                 
      createUserQuery(dbase,
          "INSERT INTO usr(login, password, secret, rights) "
          "VALUES (?, ?, ?, ?)"),
      getTopicsQuery(dbase,
          "SELECT topic FROM topics"),
      addTopicQuery(dbase,
          "INSERT OR IGNORE INTO topics(topic) VALUES (?)"),
	  getUserQuery(dbase,
		  "SELECT * FROM usr WHERE login == (?)")
{} 


IDataAccessor::AccessorStatus DatabaseAccessor::authorize(UserAuth const& auth) const {
    authorizeQuery.reset();
    authorizeQuery.clearBindings();
    authorizeQuery.bind(1, auth.login);

    if (!authorizeQuery.executeStep()) {
        authorizeQuery.reset();
        return IDataAccessor::AccessorStatus::INVALID_PASSWORD;
    }

    const std::string password = authorizeQuery.getColumn(0).getString();
    const std::string secret   = authorizeQuery.getColumn(1).getString();
    const int         rights   = authorizeQuery.getColumn(2).getInt();

    authorizeQuery.reset();

    if (auth.password != password) return IDataAccessor::AccessorStatus::INVALID_PASSWORD;
    if (auth.secret   != secret)   return IDataAccessor::AccessorStatus::INVALID_SECRET;
    if (auth.rights   != rights)   return IDataAccessor::AccessorStatus::FAILURE;

    return IDataAccessor::AccessorStatus::SUCCESS;
}



void DatabaseAccessor::getTopics(TopicSet& topicSet) const {
    getTopicsQuery.reset();
    getTopicsQuery.clearBindings();

    while (getTopicsQuery.executeStep()) {
        topicSet.insert(getTopicsQuery.getColumn(0).getString());
    }

    getTopicsQuery.reset();
}


IDataAccessor::AccessorStatus DatabaseAccessor::createUser(UserAuth const& auth) {
	const char* methodName = "DatabaseAccessor::createUser(UserAuth const&)";
	std::vector<std::string> dbResponse;

	createUserQuery.reset();
	createUserQuery.clearBindings();

	createUserQuery.bind(1, auth.login);
	createUserQuery.bind(2, auth.password);
	createUserQuery.bind(3, auth.secret);
	createUserQuery.bind(4, auth.rights);
	try {
		createUserQuery.executeStep();
	} catch(std::exception &ex) {
		logError << std::string{methodName} + " failed: user probably exists";
		return(IDataAccessor::AccessorStatus::USER_ALREADY_EXISTS);
	}

	return(IDataAccessor::AccessorStatus::SUCCESS);
}

void DatabaseAccessor::addTopic(std::string const& topic) { 
	addTopicQuery.reset();
	addTopicQuery.clearBindings();

	addTopicQuery.bind(1, topic);
	addTopicQuery.executeStep();
}

UserAuth DatabaseAccessor::getUser(std::string const& login) const {
	UserAuth auth;

	getUserQuery.reset();
	getUserQuery.clearBindings();

	getUserQuery.bind(1, login);
	getUserQuery.executeStep();

	getUserQuery.getColumnCount();

	auth.login =	getUserQuery.getColumn(0).getString();
	auth.password = getUserQuery.getColumn(1).getString();
	auth.secret =	getUserQuery.getColumn(2).getString();
	auth.rights =   getUserQuery.getColumn(3).getInt();

	return(auth);
}
