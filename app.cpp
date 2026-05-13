#include "app.h"

namespace utils {
    std::string hashPassword(const std::string& password) {
        unsigned char hash[SHA256_DIGEST_LENGTH];
        SHA256(reinterpret_cast<const unsigned char*>(password.c_str()), password.length(), hash);
        
        std::stringstream ss;
        for(int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
            char hex[3];
            snprintf(hex, sizeof(hex), "%02x", hash[i]);
            ss << hex;
        }
        return ss.str();
    }
    
    bool verifyPassword(const std::string& password, const std::string& hash) {
        return hashPassword(password) == hash;
    }
}

namespace data_access {
    Database* Database::instance = nullptr;
    
    Database::Database() : connection(nullptr) {}
    
    Database::~Database() {
        disconnect();
    }
    
    Database* Database::getInstance() {
        if (!instance) {
            instance = new Database();
        }
        return instance;
    }
    
    void Database::closeInstance() {
        if (instance) {
            delete instance;
            instance = nullptr;
        }
    }
    
    bool Database::connect(const std::string& conninfo) {
        if (connection) {
            disconnect();
        }
        
        connection = PQconnectdb(conninfo.c_str());
        
        if (PQstatus(connection) != CONNECTION_OK) {
            std::cerr << "error " << PQerrorMessage(connection) << std::endl;
            PQfinish(connection);
            connection = nullptr;
            return false;
        }
        
        return true;
    }
    
    void Database::disconnect() {
        if (connection) {
            PQfinish(connection);
            connection = nullptr;
        }
    }
    
    bool Database::isConnected() const {
        return connection && PQstatus(connection) == CONNECTION_OK;
    }
    
    PGresult* Database::executeQuery(const std::string& query) {
        if (!isConnected()) {
            std::cerr << "no connect db" << std::endl;
            return nullptr;
        }
        
        PGresult* result = PQexec(connection, query.c_str());
        
        ExecStatusType status = PQresultStatus(result);
        if (status != PGRES_COMMAND_OK && status != PGRES_TUPLES_OK) {
            std::cerr << "error executing query " << PQerrorMessage(connection) << std::endl;
        }
        
        return result;
    }
    
    void Database::clearResult(PGresult* result) {
        if (result) {
            PQclear(result);
        }
    }
    
    std::string Database::escapeString(const std::string& str) const {
        if (!isConnected()) {
            return str;
        }
        
        char* escaped = PQescapeLiteral(connection, str.c_str(), str.length());
        
        if (!escaped) {
            return str;
        }
        
        std::string result(escaped);
        PQfreemem(escaped);
        return result;
    }
    
    EmployeeRepository::EmployeeRepository() {
        db = Database::getInstance();
    }
    
    std::optional<Employee> EmployeeRepository::findByServiceNumber(const std::string& service_number) {
        std::string query = "SELECT id, service_number, password_hash, name, surname, position, role, is_active "
                           "FROM employees WHERE service_number = " + db->escapeString(service_number);
        
        PGresult* result = db->executeQuery(query);
        if (!result || PQresultStatus(result) != PGRES_TUPLES_OK || PQntuples(result) == 0) {
            db->clearResult(result);
            return std::nullopt;
        }
        
        Employee emp;
        emp.id = std::stoi(PQgetvalue(result, 0, 0));
        emp.service_number = PQgetvalue(result, 0, 1);
        emp.password_hash = PQgetvalue(result, 0, 2);
        emp.name = PQgetvalue(result, 0, 3);
        emp.surname = PQgetvalue(result, 0, 4);
        emp.position = PQgetvalue(result, 0, 5);
        emp.role = PQgetvalue(result, 0, 6);
        emp.is_active = std::string(PQgetvalue(result, 0, 7)) == "t";
        
        db->clearResult(result);
        return emp;
    }
    
    std::optional<Employee> EmployeeRepository::findById(int id) {
        std::string query = "SELECT id, service_number, password_hash, name, surname, position, role, is_active "
                           "FROM employees WHERE id = " + std::to_string(id);
        
        PGresult* result = db->executeQuery(query);
        if (!result || PQresultStatus(result) != PGRES_TUPLES_OK || PQntuples(result) == 0) {
            db->clearResult(result);
            return std::nullopt;
        }
        
        Employee emp;
        emp.id = std::stoi(PQgetvalue(result, 0, 0));
        emp.service_number = PQgetvalue(result, 0, 1);
        emp.password_hash = PQgetvalue(result, 0, 2);
        emp.name = PQgetvalue(result, 0, 3);
        emp.surname = PQgetvalue(result, 0, 4);
        emp.position = PQgetvalue(result, 0, 5);
        emp.role = PQgetvalue(result, 0, 6);
        emp.is_active = std::string(PQgetvalue(result, 0, 7)) == "t";
        
        db->clearResult(result);
        return emp;
    }
    
    std::vector<Employee> EmployeeRepository::findAll() {
        std::vector<Employee> employees;
        std::string query = "SELECT id, service_number, password_hash, name, surname, position, role, is_active "
                           "FROM employees ORDER BY id";
        
        PGresult* result = db->executeQuery(query);
        if (!result || PQresultStatus(result) != PGRES_TUPLES_OK) {
            db->clearResult(result);
            return employees;
        }
        
        for (int i = 0; i < PQntuples(result); i++) {
            Employee emp;
            emp.id = std::stoi(PQgetvalue(result, i, 0));
            emp.service_number = PQgetvalue(result, i, 1);
            emp.password_hash = PQgetvalue(result, i, 2);
            emp.name = PQgetvalue(result, i, 3);
            emp.surname = PQgetvalue(result, i, 4);
            emp.position = PQgetvalue(result, i, 5);
            emp.role = PQgetvalue(result, i, 6);
            emp.is_active = std::string(PQgetvalue(result, i, 7)) == "t";
            employees.push_back(emp);
        }
        
        db->clearResult(result);
        return employees;
    }
    
    std::vector<Employee> EmployeeRepository::findActive() {
        std::vector<Employee> employees;
        std::string query = "SELECT id, service_number, password_hash, name, surname, position, role, is_active "
                           "FROM employees WHERE is_active = true ORDER BY id";
        
        PGresult* result = db->executeQuery(query);
        if (!result || PQresultStatus(result) != PGRES_TUPLES_OK) {
            db->clearResult(result);
            return employees;
        }
        
        for (int i = 0; i < PQntuples(result); i++) {
            Employee emp;
            emp.id = std::stoi(PQgetvalue(result, i, 0));
            emp.service_number = PQgetvalue(result, i, 1);
            emp.password_hash = PQgetvalue(result, i, 2);
            emp.name = PQgetvalue(result, i, 3);
            emp.surname = PQgetvalue(result, i, 4);
            emp.position = PQgetvalue(result, i, 5);
            emp.role = PQgetvalue(result, i, 6);
            emp.is_active = std::string(PQgetvalue(result, i, 7)) == "t";
            employees.push_back(emp);
        }
        
        db->clearResult(result);
        return employees;
    }
    
    bool EmployeeRepository::create(const Employee& employee) {
        std::ostringstream query;
        query << "INSERT INTO employees (service_number, password_hash, name, surname, position, role, is_active) "
              << "VALUES (" << db->escapeString(employee.service_number) << ", "
              << db->escapeString(employee.password_hash) << ", "
              << db->escapeString(employee.name) << ", "
              << db->escapeString(employee.surname) << ", "
              << db->escapeString(employee.position) << ", "
              << db->escapeString(employee.role) << ", "
              << (employee.is_active ? "true" : "false") << ")";
        
        PGresult* result = db->executeQuery(query.str());
        bool success = result && PQresultStatus(result) == PGRES_COMMAND_OK;
        db->clearResult(result);
        return success;
    }
    
    bool EmployeeRepository::update(const Employee& employee) {
        std::ostringstream query;
        query << "UPDATE employees SET "
              << "password_hash = " << db->escapeString(employee.password_hash) << ", "
              << "name = " << db->escapeString(employee.name) << ", "
              << "surname = " << db->escapeString(employee.surname) << ", "
              << "position = " << db->escapeString(employee.position) << ", "
              << "role = " << db->escapeString(employee.role) << ", "
              << "is_active = " << (employee.is_active ? "true" : "false")
              << " WHERE id = " << employee.id;
        
        PGresult* result = db->executeQuery(query.str());
        bool success = result && PQresultStatus(result) == PGRES_COMMAND_OK;
        db->clearResult(result);
        return success;
    }
    
    bool EmployeeRepository::deactivate(const std::string& service_number) {
        std::string query = "UPDATE employees SET is_active = false WHERE service_number = " + db->escapeString(service_number);
        
        PGresult* result = db->executeQuery(query);
        bool success = result && PQresultStatus(result) == PGRES_COMMAND_OK;
        db->clearResult(result);
        return success;
    }
    
    bool EmployeeRepository::delete_employee(int id) {
        std::string query = "DELETE FROM employees WHERE id = " + std::to_string(id);
        
        PGresult* result = db->executeQuery(query);
        bool success = result && PQresultStatus(result) == PGRES_COMMAND_OK;
        db->clearResult(result);
        return success;
    }
    
    bool EmployeeRepository::exists(const std::string& service_number) {
        return findByServiceNumber(service_number).has_value();
    }
    
    VesselRepository::VesselRepository() {
        db = Database::getInstance();
    }
    
    std::optional<Vessel> VesselRepository::findById(int id) {
        std::string query = "SELECT id, name, type, registration_number FROM vessels WHERE id = " + std::to_string(id);
        
        PGresult* result = db->executeQuery(query);
        if (!result || PQresultStatus(result) != PGRES_TUPLES_OK || PQntuples(result) == 0) {
            db->clearResult(result);
            return std::nullopt;
        }
        
        Vessel vessel;
        vessel.id = std::stoi(PQgetvalue(result, 0, 0));
        vessel.name = PQgetvalue(result, 0, 1);
        vessel.type = PQgetvalue(result, 0, 2);
        vessel.registration_number = PQgetvalue(result, 0, 3);
        
        db->clearResult(result);
        return vessel;
    }
    
    std::vector<Vessel> VesselRepository::findAll() {
        std::vector<Vessel> vessels;
        std::string query = "SELECT id, name, type, registration_number FROM vessels ORDER BY id";
        
        PGresult* result = db->executeQuery(query);
        if (!result || PQresultStatus(result) != PGRES_TUPLES_OK) {
            db->clearResult(result);
            return vessels;
        }
        
        for (int i = 0; i < PQntuples(result); i++) {
            Vessel vessel;
            vessel.id = std::stoi(PQgetvalue(result, i, 0));
            vessel.name = PQgetvalue(result, i, 1);
            vessel.type = PQgetvalue(result, i, 2);
            vessel.registration_number = PQgetvalue(result, i, 3);
            vessels.push_back(vessel);
        }
        
        db->clearResult(result);
        return vessels;
    }
    
    bool VesselRepository::create(const Vessel& vessel) {
        std::ostringstream query;
        query << "INSERT INTO vessels (name, type, registration_number) "
              << "VALUES (" << db->escapeString(vessel.name) << ", "
              << db->escapeString(vessel.type) << ", "
              << db->escapeString(vessel.registration_number) << ")";
        
        PGresult* result = db->executeQuery(query.str());
        bool success = result && PQresultStatus(result) == PGRES_COMMAND_OK;
        db->clearResult(result);
        return success;
    }
    
    bool VesselRepository::update(const Vessel& vessel) {
        std::ostringstream query;
        query << "UPDATE vessels SET "
              << "name = " << db->escapeString(vessel.name) << ", "
              << "type = " << db->escapeString(vessel.type) << ", "
              << "registration_number = " << db->escapeString(vessel.registration_number)
              << " WHERE id = " << vessel.id;
        
        PGresult* result = db->executeQuery(query.str());
        bool success = result && PQresultStatus(result) == PGRES_COMMAND_OK;
        db->clearResult(result);
        return success;
    }
    
    bool VesselRepository::delete_vessel(int id) {
        std::string query = "DELETE FROM vessels WHERE id = " + std::to_string(id);
        
        PGresult* result = db->executeQuery(query);
        bool success = result && PQresultStatus(result) == PGRES_COMMAND_OK;
        db->clearResult(result);
        return success;
    }
    
    int VesselRepository::countIncidents(int vessel_id) {
        std::string query = "SELECT COUNT(*) FROM incidents WHERE vessel_id = " + std::to_string(vessel_id);
        
        PGresult* result = db->executeQuery(query);
        if (!result || PQresultStatus(result) != PGRES_TUPLES_OK) {
            db->clearResult(result);
            return -1;
        }
        
        int count = std::stoi(PQgetvalue(result, 0, 0));
        db->clearResult(result);
        return count;
    }
    
    IncidentRepository::IncidentRepository() {
        db = Database::getInstance();
    }
    
    std::optional<Incident> IncidentRepository::findById(int id) {
        std::string query = "SELECT id, employee_id, vessel_id, type, status, description, created_at, decided_at "
                           "FROM incidents WHERE id = " + std::to_string(id);
        
        PGresult* result = db->executeQuery(query);
        if (!result || PQresultStatus(result) != PGRES_TUPLES_OK || PQntuples(result) == 0) {
            db->clearResult(result);
            return std::nullopt;
        }
        
        Incident incident;
        incident.id = std::stoi(PQgetvalue(result, 0, 0));
        incident.employee_id = std::stoi(PQgetvalue(result, 0, 1));
        incident.vessel_id = std::stoi(PQgetvalue(result, 0, 2));
        incident.type = PQgetvalue(result, 0, 3);
        incident.status = PQgetvalue(result, 0, 4);
        incident.description = PQgetvalue(result, 0, 5);
        incident.created_at = PQgetvalue(result, 0, 6);
        incident.decided_at = PQgetvalue(result, 0, 7) ? PQgetvalue(result, 0, 7) : "";
        
        db->clearResult(result);
        return incident;
    }
    
    std::vector<Incident> IncidentRepository::findAll() {
        std::vector<Incident> incidents;
        std::string query = "SELECT id, employee_id, vessel_id, type, status, description, created_at, decided_at "
                           "FROM incidents ORDER BY created_at DESC";
        
        PGresult* result = db->executeQuery(query);
        if (!result || PQresultStatus(result) != PGRES_TUPLES_OK) {
            db->clearResult(result);
            return incidents;
        }
        
        for (int i = 0; i < PQntuples(result); i++) {
            Incident incident;
            incident.id = std::stoi(PQgetvalue(result, i, 0));
            incident.employee_id = std::stoi(PQgetvalue(result, i, 1));
            incident.vessel_id = std::stoi(PQgetvalue(result, i, 2));
            incident.type = PQgetvalue(result, i, 3);
            incident.status = PQgetvalue(result, i, 4);
            incident.description = PQgetvalue(result, i, 5);
            incident.created_at = PQgetvalue(result, i, 6);
            incident.decided_at = PQgetvalue(result, i, 7) ? PQgetvalue(result, i, 7) : "";
            incidents.push_back(incident);
        }
        
        db->clearResult(result);
        return incidents;
    }
    
    std::vector<Incident> IncidentRepository::findByEmployeeId(int employee_id) {
        std::vector<Incident> incidents;
        std::string query = "SELECT id, employee_id, vessel_id, type, status, description, created_at, decided_at "
                           "FROM incidents WHERE employee_id = " + std::to_string(employee_id) + " ORDER BY created_at DESC";
        
        PGresult* result = db->executeQuery(query);
        if (!result || PQresultStatus(result) != PGRES_TUPLES_OK) {
            db->clearResult(result);
            return incidents;
        }
        
        for (int i = 0; i < PQntuples(result); i++) {
            Incident incident;
            incident.id = std::stoi(PQgetvalue(result, i, 0));
            incident.employee_id = std::stoi(PQgetvalue(result, i, 1));
            incident.vessel_id = std::stoi(PQgetvalue(result, i, 2));
            incident.type = PQgetvalue(result, i, 3);
            incident.status = PQgetvalue(result, i, 4);
            incident.description = PQgetvalue(result, i, 5);
            incident.created_at = PQgetvalue(result, i, 6);
            incident.decided_at = PQgetvalue(result, i, 7) ? PQgetvalue(result, i, 7) : "";
            incidents.push_back(incident);
        }
        
        db->clearResult(result);
        return incidents;
    }
    
    std::vector<Incident> IncidentRepository::findByStatus(const std::string& status) {
        std::vector<Incident> incidents;
        std::string query = "SELECT id, employee_id, vessel_id, type, status, description, created_at, decided_at "
                           "FROM incidents WHERE status = " + db->escapeString(status) + " ORDER BY created_at DESC";
        
        PGresult* result = db->executeQuery(query);
        if (!result || PQresultStatus(result) != PGRES_TUPLES_OK) {
            db->clearResult(result);
            return incidents;
        }
        
        for (int i = 0; i < PQntuples(result); i++) {
            Incident incident;
            incident.id = std::stoi(PQgetvalue(result, i, 0));
            incident.employee_id = std::stoi(PQgetvalue(result, i, 1));
            incident.vessel_id = std::stoi(PQgetvalue(result, i, 2));
            incident.type = PQgetvalue(result, i, 3);
            incident.status = PQgetvalue(result, i, 4);
            incident.description = PQgetvalue(result, i, 5);
            incident.created_at = PQgetvalue(result, i, 6);
            incident.decided_at = PQgetvalue(result, i, 7) ? PQgetvalue(result, i, 7) : "";
            incidents.push_back(incident);
        }
        
        db->clearResult(result);
        return incidents;
    }
    
    bool IncidentRepository::create(const Incident& incident) {
        std::ostringstream query;
        query << "INSERT INTO incidents (employee_id, vessel_id, type, status, description, created_at) "
              << "VALUES (" << incident.employee_id << ", "
              << incident.vessel_id << ", "
              << db->escapeString(incident.type) << ", "
              << db->escapeString(incident.status) << ", "
              << db->escapeString(incident.description) << ", "
              << "NOW())";
        
        PGresult* result = db->executeQuery(query.str());
        bool success = result && PQresultStatus(result) == PGRES_COMMAND_OK;
        db->clearResult(result);
        return success;
    }
    
    bool IncidentRepository::update(const Incident& incident) {
        std::ostringstream query;
        query << "UPDATE incidents SET "
              << "type = " << db->escapeString(incident.type) << ", "
              << "status = " << db->escapeString(incident.status) << ", "
              << "description = " << db->escapeString(incident.description);
        
        if (!incident.decided_at.empty()) {
            query << ", decided_at = " << db->escapeString(incident.decided_at);
        }
        
        query << " WHERE id = " << incident.id;
        
        PGresult* result = db->executeQuery(query.str());
        bool success = result && PQresultStatus(result) == PGRES_COMMAND_OK;
        db->clearResult(result);
        return success;
    }
    
    bool IncidentRepository::delete_incident(int id) {
        std::string query = "DELETE FROM incidents WHERE id = " + std::to_string(id);
        
        PGresult* result = db->executeQuery(query);
        bool success = result && PQresultStatus(result) == PGRES_COMMAND_OK;
        db->clearResult(result);
        return success;
    }
    
    int IncidentRepository::countByStatus(const std::string& status) {
        std::string query = "SELECT COUNT(*) FROM incidents WHERE status = " + db->escapeString(status);
        
        PGresult* result = db->executeQuery(query);
        if (!result || PQresultStatus(result) != PGRES_TUPLES_OK) {
            db->clearResult(result);
            return -1;
        }
        
        int count = std::stoi(PQgetvalue(result, 0, 0));
        db->clearResult(result);
        return count;
    }
    
    int IncidentRepository::countAll() {
        std::string query = "SELECT COUNT(*) FROM incidents";
        
        PGresult* result = db->executeQuery(query);
        if (!result || PQresultStatus(result) != PGRES_TUPLES_OK) {
            db->clearResult(result);
            return -1;
        }
        
        int count = std::stoi(PQgetvalue(result, 0, 0));
        db->clearResult(result);
        return count;
    }
}

namespace business_logic {
    AuthService::AuthService() {}
    
    std::optional<data_access::Employee> AuthService::login(const std::string& service_number, const std::string& password) {
        auto employee = emp_repo.findByServiceNumber(service_number);
        
        if (!employee.has_value()) {
            std::cerr << "сотрудник не найден" << std::endl;
            return std::nullopt;
        }
        
        if (!employee.value().is_active) {
            std::cerr << "аккаунт деактивирован" << std::endl;
            return std::nullopt;
        }
        
        if (!utils::verifyPassword(password, employee.value().password_hash)) {
            std::cerr << "неверный пароль" << std::endl;
            return std::nullopt;
        }
        
        return employee;
    }
    
    bool AuthService::register_employee(const std::string& service_number, const std::string& password,
                                        const std::string& name, const std::string& surname,
                                        const std::string& position, const std::string& role) {
        if (emp_repo.exists(service_number)) {
            std::cerr << "служебный номер уже занят" << std::endl;
            return false;
        }
        
        data_access::Employee emp;
        emp.service_number = service_number;
        emp.password_hash = utils::hashPassword(password);
        emp.name = name;
        emp.surname = surname;
        emp.position = position;
        emp.role = role;
        emp.is_active = true;
        
        return emp_repo.create(emp);
    }
    
    bool AuthService::deactivate_employee(const std::string& service_number) {
        return emp_repo.deactivate(service_number);
    }
    
    IncidentService::IncidentService() {}
    
    bool IncidentService::create_incident(int employee_id, int vessel_id, const std::string& type, const std::string& description) {
        auto vessel = vessel_repo.findById(vessel_id);
        
        if (!vessel.has_value()) {
            std::cerr << "судно не найдено" << std::endl;
            return false;
        }
        
        data_access::Incident incident;
        incident.employee_id = employee_id;
        incident.vessel_id = vessel_id;
        incident.type = type;
        incident.status = "Открыт";
        incident.description = description;
        
        if (incident_repo.create(incident)) {
            std::cout << "инцидент создан" << std::endl;
            return true;
        }
        
        std::cerr << "ошибка при создании инцидента" << std::endl;
        return false;
    }
    
    std::optional<data_access::Incident> IncidentService::get_incident(int id) {
        return incident_repo.findById(id);
    }
    
    std::vector<data_access::Incident> IncidentService::get_incidents_by_employee(int employee_id) {
        return incident_repo.findByEmployeeId(employee_id);
    }
    
    std::vector<data_access::Incident> IncidentService::get_all_incidents() {
        return incident_repo.findAll();
    }
    
    bool IncidentService::update_incident(int id, const std::string& type, const std::string& status, const std::string& description) {
        auto incident = incident_repo.findById(id);
        
        if (!incident.has_value()) {
            std::cerr << "инцидент не найден" << std::endl;
            return false;
        }
        
        data_access::Incident updated = incident.value();
        
        if (!type.empty()) {
            updated.type = type;
        }
        
        if (!status.empty()) {
            updated.status = status;
        }
        
        if (!description.empty()) {
            updated.description = description;
        }
        
        return incident_repo.update(updated);
    }
    
    bool IncidentService::delete_incident(int id) {
        auto incident = incident_repo.findById(id);
        
        if (!incident.has_value()) {
            std::cerr << "инцидент не найден" << std::endl;
            return false;
        }
        
        return incident_repo.delete_incident(id);
    }
    
    int IncidentService::get_total_incidents() {
        return incident_repo.countAll();
    }
    
    int IncidentService::get_open_incidents() {
        return incident_repo.countByStatus("Открыт");
    }
    
    int IncidentService::get_in_progress_incidents() {
        return incident_repo.countByStatus("В работе");
    }
    
    AdminService::AdminService() {}
    
    bool AdminService::create_employee(const std::string& service_number, const std::string& password,
                                      const std::string& name, const std::string& surname,
                                      const std::string& position, const std::string& role) {
        if (emp_repo.exists(service_number)) {
            std::cerr << "служебный номер уже существует" << std::endl;
            return false;
        }
        
        if (role != "inspector" && role != "admin") {
            std::cerr << "неверная роль, должна быть inspector или admin" << std::endl;
            return false;
        }
        
        data_access::Employee emp;
        emp.service_number = service_number;
        emp.password_hash = utils::hashPassword(password);
        emp.name = name;
        emp.surname = surname;
        emp.position = position;
        emp.role = role;
        emp.is_active = true;
        
        if (emp_repo.create(emp)) {
            std::cout << "сотрудник создан" << std::endl;
            return true;
        }
        
        std::cerr << "ошибка при создании сотрудника" << std::endl;
        return false;
    }
    
    bool AdminService::deactivate_employee(const std::string& service_number) {
        auto emp = emp_repo.findByServiceNumber(service_number);
        
        if (!emp.has_value()) {
            std::cerr << "сотрудник не найден" << std::endl;
            return false;
        }
        
        if (emp_repo.deactivate(service_number)) {
            std::cout << "сотрудник деактивирован" << std::endl;
            return true;
        }
        
        std::cerr << "ошибка при деактивации сотрудника" << std::endl;
        return false;
    }
    
    std::vector<data_access::Employee> AdminService::get_all_employees() {
        return emp_repo.findAll();
    }
    
    bool AdminService::add_vessel(const std::string& name, const std::string& type, const std::string& registration_number) {
        data_access::Vessel vessel;
        vessel.name = name;
        vessel.type = type;
        vessel.registration_number = registration_number;
        
        if (vessel_repo.create(vessel)) {
            std::cout << "судно добавлено" << std::endl;
            return true;
        }
        
        std::cerr << "ошибка при добавлении судна" << std::endl;
        return false;
    }
    
    bool AdminService::delete_vessel(int id) {
        auto vessel = vessel_repo.findById(id);
        
        if (!vessel.has_value()) {
            std::cerr << "судно не найдено" << std::endl;
            return false;
        }
        
        int incident_count = vessel_repo.countIncidents(id);
        if (incident_count > 0) {
            std::cerr << "нельзя удалить судно, с ним связано " << incident_count << " инцидентов" << std::endl;
            return false;
        }
        
        if (vessel_repo.delete_vessel(id)) {
            std::cout << "судно удалено" << std::endl;
            return true;
        }
        
        std::cerr << "ошибка при удалении судна" << std::endl;
        return false;
    }
    
    std::vector<data_access::Vessel> AdminService::get_all_vessels() {
        return vessel_repo.findAll();
    }
    
    std::optional<data_access::Vessel> AdminService::get_vessel(int id) {
        return vessel_repo.findById(id);
    }
}

namespace presentation {
    AuthMenu::AuthMenu() {}
    
    std::optional<data_access::Employee> AuthMenu::show_login_menu() {
        std::string service_number, password;

        std::cout << "служебный номер: ";
        std::getline(std::cin, service_number);
        
        std::cout << "пароль: ";
        std::getline(std::cin, password);
        
        auto employee = auth_service.login(service_number, password);
        
        if (employee.has_value()) {
            std::cout << "добро пожаловать " << employee.value().name << "!" << std::endl;
        }
        
        return employee;
    }
    
    // VesselMenu Implementation
    VesselMenu::VesselMenu() {}
    
    void VesselMenu::show_vessel_list() {
        auto vessels = admin_service.get_all_vessels();
        
        if (vessels.empty()) {
            std::cout << "нет судов в системе" << std::endl;
            return;
        }
        
        std::cout << "\nсписок судов:" << std::endl;
        std::cout << std::left << std::setw(5) << "id" << std::setw(30) << "название" 
                  << std::setw(20) << "тип" << std::setw(20) << "регистрационный номер" << std::endl;
        std::cout << std::string(75, '-') << std::endl;
        
        for (const auto& vessel : vessels) {
            std::cout << std::left << std::setw(5) << vessel.id 
                      << std::setw(30) << vessel.name
                      << std::setw(30) << vessel.type
                      << std::setw(30) << " " << vessel.registration_number << std::endl;
        }
    }
    
    void VesselMenu::show_vessel_details() {
        int vessel_id;
        std::cout << "\nдетальная карточка судна:" << std::endl;
        std::cout << "введите id судна: ";
        std::cin >> vessel_id;
        std::cin.ignore();
        
        auto vessel = admin_service.get_vessel(vessel_id);
        
        if (!vessel.has_value()) {
            std::cout << "судно не найдено" << std::endl;
            return;
        }
        
        auto v = vessel.value();
        std::cout << "\nинформация о судне:" << std::endl;
        std::cout << "id: " << v.id << std::endl;
        std::cout << "название: " << v.name << std::endl;
        std::cout << "тип: " << v.type << std::endl;
        std::cout << "регистрационный номер: " << v.registration_number << std::endl;
    }
    
    IncidentMenu::IncidentMenu() {}
    
    void IncidentMenu::create_incident(const data_access::Employee& current_user) {
        int vessel_id;
        std::string type, description;
        
        std::cout << "\nсоздание инцидента:" << std::endl;
        
        auto vessels = admin_service.get_all_vessels();
        if (vessels.empty()) {
            std::cout << "нет судов в системе" << std::endl;
            return;
        }
        
        std::cout << "доступные суда:" << std::endl;
        for (const auto& v : vessels) {
            std::cout << "  id " << v.id << ": " << v.name << std::endl;
        }
        
        std::cout << "введите id судна: ";
        std::cin >> vessel_id;
        std::cin.ignore();
        
        std::cout << "тип инцидента: ";
        std::getline(std::cin, type);
        
        std::cout << "описание: ";
        std::getline(std::cin, description);
        
        incident_service.create_incident(current_user.id, vessel_id, type, description);
    }
    
    void IncidentMenu::show_my_incidents(const data_access::Employee& current_user) {
        std::vector<data_access::Incident> incidents;
        
        if (current_user.role == "inspector") {
            incidents = incident_service.get_incidents_by_employee(current_user.id);
        } else if (current_user.role == "admin") {
            incidents = incident_service.get_all_incidents();
        }
        
        if (incidents.empty()) {
            std::cout << "\nмои инциденты:" << std::endl;
            std::cout << "нет инцидентов" << std::endl;
            return;
        }
        
        std::cout << "\nмои инциденты:" << std::endl;
        std::cout << std::left << std::setw(5) << "id" << std::setw(15) << "тип" 
                  << std::setw(10) << "судно id " << std::setw(12) << " статус " 
                  << std::setw(30) << " описание " << std::endl;
        std::cout << std::string(72, '-') << std::endl;
        
        for (const auto& incident : incidents) {
            std::cout << std::left << std::setw(5) << incident.id
                      << std::setw(15) << incident.type
                      << std::setw(10) << incident.vessel_id
                      << std::setw(12) << incident.status << "  "
                      << std::setw(30) << (incident.description.length() > 29 ? 
                          incident.description.substr(0, 26) + "..." : incident.description) << std::endl;
        }
    }
    
    void IncidentMenu::show_all_incidents() {
        auto incidents = incident_service.get_all_incidents();
        
        if (incidents.empty()) {
            std::cout << "\nвсе инциденты:" << std::endl;
            std::cout << "нет инцидентов" << std::endl;
            return;
        }
        
        std::cout << "\nвсе инциденты:" << std::endl;
        std::cout << std::left << std::setw(5) << "id" << std::setw(15) << "тип" 
                  << std::setw(10) << "судно id" << std::setw(12) << "статус" 
                  << std::setw(30) << "описание" << std::endl;
        std::cout << std::string(72, '-') << std::endl;
        
        for (const auto& incident : incidents) {
            std::cout << std::left << std::setw(5) << incident.id
                      << std::setw(15) << incident.type
                      << std::setw(10) << incident.vessel_id
                      << std::setw(12) << incident.status
                      << std::setw(30) << (incident.description.length() > 29 ? 
                          incident.description.substr(0, 26) + "..." : incident.description) << std::endl;
        }
    }
    
    void IncidentMenu::update_incident() {
        int incident_id;
        std::string type, status, description;
        
        std::cout << "\nизменение инцидента:" << std::endl;
        std::cout << "введите id инцидента: ";
        std::cin >> incident_id;
        std::cin.ignore();
        
        auto incident = incident_service.get_incident(incident_id);
        if (!incident.has_value()) {
            std::cout << "инцидент не найден" << std::endl;
            return;
        }
        
        std::cout << "введите новый тип: ";
        std::getline(std::cin, type);
        
        std::cout << "введите новый статус: ";
        std::getline(std::cin, status);
        
        std::cout << "введите новое описание: ";
        std::getline(std::cin, description);
        
        incident_service.update_incident(incident_id, type, status, description);
        std::cout << "инцидент обновлен" << std::endl;
    }
    
    void IncidentMenu::delete_incident() {
        int incident_id;
        
        std::cout << "\nудаление инцидента:" << std::endl;
        std::cout << "введите id инцидента: ";
        std::cin >> incident_id;
        std::cin.ignore();
        
        incident_service.delete_incident(incident_id);
        std::cout << "инцидент удален" << std::endl;
    }
    
    AdminMenu::AdminMenu() {}
    
    void AdminMenu::show_employee_management() {
        int choice;
        bool exit_menu = false;
        
        while (!exit_menu) {
            std::cout << "\nуправление сотрудниками:" << std::endl;
            std::cout << "1. создать сотрудника" << std::endl;
            std::cout << "2. деактивировать сотрудника" << std::endl;
            std::cout << "3. назад" << std::endl;
            
            std::cin >> choice;
            std::cin.ignore();
            
            switch (choice) {
                case 1:
                    create_employee();
                    break;
                case 2:
                    deactivate_employee();
                    break;
                case 3:
                    exit_menu = true;
                    break;
                default:
                    std::cout << "неверный выбор" << std::endl;
            }
        }
    }
    
    void AdminMenu::show_vessel_management() {
        int choice;
        bool exit_menu = false;
        
        while (!exit_menu) {
            std::cout << "\nуправление судами:" << std::endl;
            std::cout << "1. добавить судно" << std::endl;
            std::cout << "2. удалить судно" << std::endl;
            std::cout << "3. назад" << std::endl;
            
            std::cin >> choice;
            std::cin.ignore();
            
            switch (choice) {
                case 1:
                    add_vessel();
                    break;
                case 2:
                    delete_vessel();
                    break;
                case 3:
                    exit_menu = true;
                    break;
                default:
                    std::cout << "неверный выбор" << std::endl;
            }
        }
    }
    
    void AdminMenu::create_employee() {
        std::string service_number, password, name, surname, position, role;
        
        std::cout << "\nсоздание сотрудника:" << std::endl;
        std::cout << "служебный номер: ";
        std::getline(std::cin, service_number);
        
        std::cout << "имя: ";
        std::getline(std::cin, name);
        
        std::cout << "фамилия: ";
        std::getline(std::cin, surname);
        
        std::cout << "должность: ";
        std::getline(std::cin, position);
        
        std::cout << "роль (inspector или admin): ";
        std::getline(std::cin, role);
        
        std::cout << "пароль: ";
        std::getline(std::cin, password);
        
        admin_service.create_employee(service_number, password, name, surname, position, role);
    }
    
    void AdminMenu::deactivate_employee() {
        std::string service_number;
        
        std::cout << "\nдеактивация сотрудника:" << std::endl;
        std::cout << "служебный номер: ";
        std::getline(std::cin, service_number);
        
        admin_service.deactivate_employee(service_number);
    }
    
    void AdminMenu::add_vessel() {
        std::string name, type, registration_number;
        
        std::cout << "\nдобавление судна:" << std::endl;
        std::cout << "название: ";
        std::getline(std::cin, name);
        
        std::cout << "тип: ";
        std::getline(std::cin, type);
        
        std::cout << "регистрационный номер: ";
        std::getline(std::cin, registration_number);
        
        admin_service.add_vessel(name, type, registration_number);
    }
    
    void AdminMenu::delete_vessel() {
        int vessel_id;
        
        std::cout << "\nудаление судна:" << std::endl;
        std::cout << "id судна: ";
        std::cin >> vessel_id;
        std::cin.ignore();
        
        admin_service.delete_vessel(vessel_id);
    }
    
    MainMenu::MainMenu() : current_user(std::nullopt) {}
    
    void MainMenu::run() {
        int choice;
        bool running = true;
        
        while (running) {
            show_main_menu();
            
            std::cin >> choice;
            std::cin.ignore();
            
            switch (choice) {
                case 1: {
                    auto user = auth_menu.show_login_menu();
                    if (user.has_value()) {
                        current_user = user;
                    }
                    break;
                }
                case 2:
                    if (!current_user.has_value()) {
                        std::cout << "надо войти в систему" << std::endl;
                    } else {
                        show_statistics();
                    }
                    break;
                    
                case 3:
                    if (!current_user.has_value()) {
                        std::cout << "надо войти в систему" << std::endl;
                    } else {
                        vessel_menu.show_vessel_list();
                    }
                    break;
                    
                case 4:
                    if (!current_user.has_value()) {
                        std::cout << "надо войти в систему" << std::endl;
                    } else {
                        vessel_menu.show_vessel_details();
                    }
                    break;
                    
                case 5:
                    if (!current_user.has_value()) {
                        std::cout << "надо войти в систему" << std::endl;
                    } else if (current_user.value().role != "inspector" && current_user.value().role != "admin") {
                        std::cout << "у вас нет прав" << std::endl;
                    } else {
                        incident_menu.create_incident(current_user.value());
                    }
                    break;
                    
                case 6:
                    if (!current_user.has_value()) {
                        std::cout << "надо войти в систему" << std::endl;
                    } else {
                        incident_menu.show_my_incidents(current_user.value());
                    }
                    break;
                    
                case 7:
                    if (!current_user.has_value()) {
                        std::cout << "надо войти в систему" << std::endl;
                    } else {
                        incident_menu.update_incident();
                    }
                    break;
                    
                case 8:
                    if (!current_user.has_value()) {
                        std::cout << "надо войти в систему" << std::endl;
                    } else if (current_user.value().role != "admin") {
                        std::cout << "у вас нет прав" << std::endl;
                    } else {
                        incident_menu.delete_incident();
                    }
                    break;
                    
                case 9:
                    if (!current_user.has_value()) {
                        std::cout << "надо войти в систему" << std::endl;
                    } else if (current_user.value().role != "admin") {
                        std::cout << "у вас нет прав" << std::endl;
                    } else {
                        admin_menu.show_employee_management();
                    }
                    break;
                    
                case 10:
                    if (!current_user.has_value()) {
                        std::cout << "надо войти в систему" << std::endl;
                    } else if (current_user.value().role != "admin") {
                        std::cout << "у вас нет прав" << std::endl;
                    } else {
                        admin_menu.show_vessel_management();
                    }
                    break;
                    
                case 11:
                    running = false;
                    break;
                    
                default:
                    std::cout << "неверный выбор" << std::endl;
            }
        }
    }
    
    void MainMenu::show_main_menu(){
        if (current_user.has_value()) {
            std::cout << "пользователь: " << current_user.value().name << " " 
                      << current_user.value().surname << " (" << current_user.value().role << ")" << std::endl;
        } else {
            std::cout << "вы не авторизованы" << std::endl;
        }
        std::cout << "1. вход в систему" << std::endl;
        std::cout << "2. показать статистику" << std::endl;
        std::cout << "3. список судов" << std::endl;
        std::cout << "4. детальная карточка судна" << std::endl;
        std::cout << "5. создать инцидент" << std::endl;
        std::cout << "6. показать мои инциденты" << std::endl;
        std::cout << "7. изменить инцидент" << std::endl;
        std::cout << "8. удалить инцидент" << std::endl;
        std::cout << "9. управление сотрудниками" << std::endl;
        std::cout << "10. управление судами" << std::endl;
        std::cout << "11. выход" << std::endl;
    }
    
    void MainMenu::show_statistics() {
        int total = incident_service.get_total_incidents();
        int open = incident_service.get_open_incidents();
        int in_progress = incident_service.get_in_progress_incidents();
        
        std::cout << "\nстатистика" << std::endl;
        std::cout << "общее число инцидентов: " << total << std::endl;
        std::cout << "инциденты со статусом 'Открыт': " << open << std::endl;
        std::cout << "инциденты со статусом 'В работе': " << in_progress << std::endl;
    }
}
