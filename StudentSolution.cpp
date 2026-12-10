#include "acequia_manager.h"
#include "gate_controller.h"
#include <iostream>



void solveProblems(WaterManager& manager)
{
	GateController* ctrl = manager.getController();
    if (!ctrl) return;

    while (!manager.allResidentsSatisfied() && manager.hasStepsRemaining()) 
    {
        int step = manager.getStepCount();

        if (step < 15) 
        {
            // close check gate to allow pressure
            ctrl->setOpening("CHK-1", 0.35);

            // Open the resident turnouts 
            ctrl->setOpening("TO-1A", 0.55);
            ctrl->setOpening("TO-1B", 0.50);
            ctrl->setOpening("TO-1C", 0.45);

            // Keep downstream turnouts closed while pressure builds 
            ctrl->closeGate("TO-2A");
            ctrl->closeGate("TO-2B");
            ctrl->closeGate("TO-3A");
            ctrl->setOpening("CHK-2", 0.50);
        }

		//maybe print each step
        std::cout<<"Step: " <<step <<std::endl;
        manager.printNetworkReport();
		
        //this moves the step forward
        manager.step();
    }
}

