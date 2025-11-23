#include <sql.h>
#include <sqlext.h>
#include <iostream>
#include <string>

class DictFiller {
private:
    SQLHENV hEnv = SQL_NULL_HANDLE;
    SQLHDBC hDbc = SQL_NULL_HANDLE;

    bool connect() {
        SQLRETURN ret = SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &hEnv);
        if (ret != SQL_SUCCESS && ret != SQL_SUCCESS_WITH_INFO) return false;

        SQLSetEnvAttr(hEnv, SQL_ATTR_ODBC_VERSION, (SQLPOINTER)SQL_OV_ODBC3, 0);
        ret = SQLAllocHandle(SQL_HANDLE_DBC, hEnv, &hDbc);
        if (ret != SQL_SUCCESS && ret != SQL_SUCCESS_WITH_INFO) return false;

        ret = SQLConnect(hDbc,
            (SQLCHAR*)"rab_dsn", SQL_NTS,
            (SQLCHAR*)"", SQL_NTS,
            (SQLCHAR*)"", SQL_NTS);

        return (ret == SQL_SUCCESS || ret == SQL_SUCCESS_WITH_INFO);
    }

    void disconnect() {
        if (hDbc != SQL_NULL_HANDLE) SQLDisconnect(hDbc);
        if (hDbc != SQL_NULL_HANDLE) SQLFreeHandle(SQL_HANDLE_DBC, hDbc);
        if (hEnv != SQL_NULL_HANDLE) SQLFreeHandle(SQL_HANDLE_ENV, hEnv);
    }

    bool execute(const std::string& sql) {
        SQLHSTMT hStmt;
        SQLRETURN ret = SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &hStmt);
        if (ret != SQL_SUCCESS && ret != SQL_SUCCESS_WITH_INFO) return false;

        ret = SQLExecDirect(hStmt, (SQLCHAR*)sql.c_str(), SQL_NTS);
        bool ok = (ret == SQL_SUCCESS || ret == SQL_SUCCESS_WITH_INFO);
        if (!ok) {
            SQLCHAR sqlState[6], message[512];
            SQLINTEGER nativeError;
            SQLGetDiagRec(SQL_HANDLE_STMT, hStmt, 1, sqlState, &nativeError, message, sizeof(message), nullptr);
            std::cerr << "Ошибка выполнения SQL:\n" << sql << "\nСообщение: " << message
                      << " (SQLSTATE: " << sqlState << ")\n";
        }
        SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
        return ok;
    }

    // Вспомогательный метод: подсчитать количество строк в таблице
    int countRows(const std::string& table) {
        SQLHSTMT hStmt;
        SQLRETURN ret = SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &hStmt);
        if (ret != SQL_SUCCESS && ret != SQL_SUCCESS_WITH_INFO) return -1;

        std::string query = "SELECT COUNT(*) FROM " + table;
        ret = SQLExecDirect(hStmt, (SQLCHAR*)query.c_str(), SQL_NTS);
        if (ret != SQL_SUCCESS && ret != SQL_SUCCESS_WITH_INFO) {
            SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
            return -1;
        }

        SQLINTEGER count = 0;
        SQLBindCol(hStmt, 1, SQL_C_SLONG, &count, 0, nullptr);
        ret = SQLFetch(hStmt);
        SQLFreeHandle(SQL_HANDLE_STMT, hStmt);

        if (ret == SQL_SUCCESS || ret == SQL_SUCCESS_WITH_INFO) {
            return static_cast<int>(count);
        }
        return -1;
    }

public:
    bool run() {
        if (!connect()) {
            std::cerr << "❌ Не удалось подключиться к БД через DSN 'rab_dsn'\n";
            return false;
        }

        std::cout << "✅ Подключено к БД.\n";

        const int EXPECTED_COUNT = 12;

        // 1. Формы собственности
        if (countRows("ownership_form") == EXPECTED_COUNT) {
            std::cout << "ownership_form уже заполнена.\n";
        } else {
            std::cout << "Заполняем ownership_form...\n";
            execute(R"(
                INSERT INTO ownership_form (name)
                SELECT DISTINCT unnest(ARRAY[
                    'Частная', 'Государственная', 'Муниципальная',
                    'Смешанная', 'Иностранная', 'Общественная',
                    'Кооперативная', 'Акционерная', 'Частично государственная',
                    'Международная', 'Некоммерческая', 'Собственность субъекта РФ'
                ]) AS name
                ON CONFLICT (name) DO NOTHING;
            )");
        }

        // 2. Организационно-правовые формы
        if (countRows("legal_form") == EXPECTED_COUNT) {
            std::cout << "legal_form уже заполнена.\n";
        } else {
            std::cout << "Заполняем legal_form...\n";
            execute(R"(
                INSERT INTO legal_form (name)
                SELECT DISTINCT unnest(ARRAY[
                    'ООО', 'АО', 'ПАО', 'ИП', 'ЗАО', 'ОАО',
                    'НКО', 'ТСЖ', 'ФГУП', 'МУП', 'КФХ', 'СНТ'
                ]) AS name
                ON CONFLICT (name) DO NOTHING;
            )");
        }

        // 3. Категории товаров
        if (countRows("product_category") == EXPECTED_COUNT) {
            std::cout << "product_category уже заполнена.\n";
        } else {
            std::cout << "Заполняем product_category...\n";
            execute(R"(
                INSERT INTO product_category (name)
                SELECT 'Категория ' || g AS name
                FROM generate_series(1, 12) AS g
                ON CONFLICT (name) DO NOTHING;
            )");
        }

        // 4. Условия поставки
        if (countRows("delivery_terms") == EXPECTED_COUNT) {
            std::cout << "delivery_terms уже заполнена.\n";
        } else {
            std::cout << "Заполняем delivery_terms...\n";
            execute(R"(
                INSERT INTO delivery_terms (description)
                SELECT 'Условие поставки ' || g AS description
                FROM generate_series(1, 12) AS g
                ON CONFLICT (description) DO NOTHING;
            )");
        }

        std::cout << "✅ Заполнение справочников завершено.\n";
        disconnect();
        return true;
    }
};

int main() {
    DictFiller filler;
    return filler.run() ? 0 : 1;
}