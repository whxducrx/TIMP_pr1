#ifndef APP_H
#define APP_H

#include <string>
#include <vector>
#include <optional>
#include <memory>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <cctype>
#include <libpq-fe.h>
#include <openssl/sha.h>

namespace data_access {
    struct Employee {
        int id;
        std::string service_number;
        std::string password_hash;
        std::string name;
        std::string surname;
        std::string position;
        std::string role;
        bool is_active;
        
        Employee() : id(0), is_active(true) {}
    };
    
    struct Vessel {
        int id;
        std::string name;
        std::string type;
        std::string registration_number;
        
        Vessel() : id(0) {}
    };
    
    struct Incident {
        int id;
        int employee_id;
        int vessel_id;
        std::string type;
        std::string status;
        std::string description;
        std::string created_at;
        std::string decided_at;
        
        Incident() : id(0), employee_id(0), vessel_id(0), status("Открыт") {}
    };
    
    class Database {
    private:
        PGconn* connection;
        static Database* instance;
        
        Database();
        ~Database();
        Database(const Database&) = delete;
        Database& operator=(const Database&) = delete;
    
    public:
        static Database* getInstance();
        static void closeInstance();
        
        bool connect(const std::string& conninfo);
        void disconnect();
        bool isConnected() const;
        
        PGresult* executeQuery(const std::string& query);
        void clearResult(PGresult* result);
        std::string escapeString(const std::string& str) const;
    };
    
    class EmployeeRepository {
    private:
        Database* db;
    public:
        EmployeeRepository();
        
        std::optional<Employee> findByServiceNumber(const std::string& service_number);
        std::optional<Employee> findById(int id);
        std::vector<Employee> findAll();
        std::vector<Employee> findActive();
        
        bool create(const Employee& employee);
        bool update(const Employee& employee);
        bool deactivate(const std::string& service_number);
        bool delete_employee(int id);
        bool exists(const std::string& service_number);
    };
    
    class VesselRepository {
    private:
        Database* db;
    public:
        VesselRepository();
        
        std::optional<Vessel> findById(int id);
        std::vector<Vessel> findAll();
        
        bool create(const Vessel& vessel);
        bool update(const Vessel& vessel);
        bool delete_vessel(int id);
        
        int countIncidents(int vessel_id);
    };
    
    class IncidentRepository {
    private:
        Database* db;
    public:
        IncidentRepository();
        
        std::optional<Incident> findById(int id);
        std::vector<Incident> findAll();
        std::vector<Incident> findByEmployeeId(int employee_id);
        std::vector<Incident> findByStatus(const std::string& status);
        
        bool create(const Incident& incident);
        bool update(const Incident& incident);
        bool delete_incident(int id);
        
        int countByStatus(const std::string& status);
        int countAll();
    };
}

namespace business_logic {
    class AuthService {
    private:
        data_access::EmployeeRepository emp_repo;
        
    public:
        AuthService();
        
        std::optional<data_access::Employee> login(const std::string& service_number, const std::string& password);
        bool register_employee(const std::string& service_number, const std::string& password,
                              const std::string& name, const std::string& surname,
                              const std::string& position, const std::string& role);
        bool deactivate_employee(const std::string& service_number);
    };
    
    class IncidentService {
    private:
        data_access::IncidentRepository incident_repo;
        data_access::VesselRepository vessel_repo;
        
    public:
        IncidentService();
        
        bool create_incident(int employee_id, int vessel_id, const std::string& type, const std::string& description);
        std::optional<data_access::Incident> get_incident(int id);
        std::vector<data_access::Incident> get_incidents_by_employee(int employee_id);
        std::vector<data_access::Incident> get_all_incidents();
        
        bool update_incident(int id, const std::string& type, const std::string& status, const std::string& description);
        bool delete_incident(int id);
        
        int get_total_incidents();
        int get_open_incidents();
        int get_in_progress_incidents();
    };
    
    class AdminService {
    private:
        data_access::EmployeeRepository emp_repo;
        data_access::VesselRepository vessel_repo;
        data_access::IncidentRepository incident_repo;
        
    public:
        AdminService();
        
        bool create_employee(const std::string& service_number, const std::string& password,
                            const std::string& name, const std::string& surname,
                            const std::string& position, const std::string& role);
        bool deactivate_employee(const std::string& service_number);
        std::vector<data_access::Employee> get_all_employees();
        
        bool add_vessel(const std::string& name, const std::string& type, const std::string& registration_number);
        bool delete_vessel(int id);
        std::vector<data_access::Vessel> get_all_vessels();
        std::optional<data_access::Vessel> get_vessel(int id);
    };
}

namespace presentation {
    class AuthMenu {
    private:
        business_logic::AuthService auth_service;
        
    public:
        AuthMenu();
        
        std::optional<data_access::Employee> show_login_menu();
    };
    
    class VesselMenu {
    private:
        business_logic::AdminService admin_service;
        
    public:
        VesselMenu();
        
        void show_vessel_list();
        void show_vessel_details();
    };
    
    class IncidentMenu {
    private:
        business_logic::IncidentService incident_service;
        business_logic::AdminService admin_service;
        
    public:
        IncidentMenu();
        
        void create_incident(const data_access::Employee& current_user);
        void show_my_incidents(const data_access::Employee& current_user);
        void show_all_incidents();
        void update_incident();
        void delete_incident();
    };
    
    class AdminMenu {
    private:
        business_logic::AdminService admin_service;
        
    public:
        AdminMenu();
        
        void show_employee_management();
        void show_vessel_management();
        void create_employee();
        void deactivate_employee();
        void add_vessel();
        void delete_vessel();
    };
    
    class MainMenu {
    private:
        business_logic::IncidentService incident_service;
        AuthMenu auth_menu;
        VesselMenu vessel_menu;
        IncidentMenu incident_menu;
        AdminMenu admin_menu;
        
        std::optional<data_access::Employee> current_user;
        
        void show_main_menu();
        void show_statistics();
        
    public:
        MainMenu();
        
        void run();
    };
}

namespace utils {
    std::string hashPassword(const std::string& password);
    bool verifyPassword(const std::string& password, const std::string& hash);
}

#endif
