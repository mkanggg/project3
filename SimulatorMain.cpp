#include <iostream>
#include <vector>
#include <map>
#include <string>
#include "acequia_manager.h"
#include "gate_controller.h"


int main(int argc, char *argv[]){


	GateController controller;
    WaterManager manager(&controller, 10.0, 100); // dt = 10.0 s, maxSteps = 80

    // Initialize river, canal reaches, check gates, residents, and turnouts
    manager.initializeSimulation(0.45, 110.0);
	//showing the initial values
	if(argc == 1)
	{

		manager.printInitialState();
	
		std::cout<<"------------------------------------------------------------" <<std::endl;
		std::cout<<"Please write your solution in the StudentSolution.cpp file." <<std::endl;
		std::cout<<"Your code must solve each region's water needs within the following simulation time: " <<100 <<std::endl;
		std::cout<<"When you have saved your code and ready to run the simulation:" <<std::endl;
		std::cout<<"1. Recompile using the following command: g++ -o sim_test SimulatorMain.cpp AcequiaManager.cpp StudentSolution.cpp -std=C==1" <<std::endl;
		std::cout<<"2. Run the execute (For this example, the command will be: ./sim_test.exe run)" <<std::endl;

		return 0;
	}	
	manager.printInitialState();

    solveProblems(manager);

    double finalScore = manager.computeScore();
    std::cout << "\n=== Final Simulation Result ===\n";
    std::cout << "Steps Used: " << manager.getStepCount() << " / " << manager.getMaxSteps()
                  << " (t = " << manager.getSimTime() << " s)\n";
    std::cout << "All Residents Satisfied: " << (manager.allResidentsSatisfied() ? "YES" : "NO") << "\n";
    std::cout << "Total Unmet Demand: " << manager.getTotalUnmetDemand() << " m^3\n";
    std::cout << "Total Seepage Loss: " << manager.getTotalSeepageLoss() << " m^3\n";
    std::cout << "Final Score: " << finalScore << "\n";

    for (const Resident* r : manager.getResidents()) 
    {
        if (r) r->printStatus();
    }
	

	return 0;

}
