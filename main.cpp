#include "app.h"

int main(){
    
    std::string conninfo = "host= dbname= user= password= port=";
    data_access::Database* db = data_access::Database::getInstance();
    
    if (!db->connect(conninfo)) {
        std::cerr << "error" << std::endl;
        return 1;
    }
    
    presentation::MainMenu menu;
    menu.run();
    data_access::Database::closeInstance();
}
