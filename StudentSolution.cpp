#include "acequia_manager.h"
#include "gate_controller.h"
#include <iostream>
#include <string>
#include <vector>

using namespace std;

// 3 helpers

// search resident list and return a pointer to the matching resident
const Resident* findResident(const vector<Resident*> &residents, string targetName)
{
    for(int i = 0; i < residents.size(); i++)  // loop through every resident 
    {
        if(residents[i] != nullptr && residents[i] ->getName() == targetName)
	{
	    return residents[i];  // return pointer to this resident
	}
    }
    return nullptr;  // return nullptr if not found
}


// return true if the name resident has met their 110 m^3 water demand
bool isResidentSatisfied(const vector<Resident*> &residents, string targetName)
{
    const Resident *r = findResident(residents, targetName);  // look up the resident
    if(r != nullptr && r->isSatisfied())  // check if resident exists and is satisfied
    {
        return true;
    }
    return false;
}


// open or close a turnout gate based on how much water the resident need
void controlTurnout(GateController *ctrl,
		const vector<Resident*> &residents,
		string gateId,
		string residentName,
		bool canOpen)
{
    const Resident *r = findResident(residents, residentName);  // look up the resident connected to this turnout
    if(r==nullptr || !canOpen || r->isSatisfied())  // close the turnout if resident doesn't exist
    {
        ctrl->closeGate(gateId);
	return;
    }

    double remaining = r->getDemand() - r->getReceived();  // calculate how much water resident need
    if(remaining>20.0)  // open full when far from goal, or slow down near goal to avoid wasting river water
    {
        ctrl->openGate(gateId, 1.0);  // open 100%
    }
    else if(remaining > 8.0)
    {
        ctrl->setOpening(gateId, 0.50);  // open 50%
    }
    else
    {
        ctrl->setOpening(gateId, 0.25);  // open 25%
    }
}

void solveProblems(WaterManager& manager)
{
	GateController* ctrl = manager.getController();  // Get the gate controller object so we can open/close gates
    if (!ctrl) return;

    while (!manager.allResidentsSatisfied() && manager.hasStepsRemaining()) // keep running until 6 resident satisfied or hit 100 steps
    {
        const vector<Resident*> &residents = manager.getResidents();  // get the current list of all 6 residents

        // check satisfaction status for Reach 1 residents
        bool done1A = isResidentSatisfied(residents, "Res_1A");
        bool done1B = isResidentSatisfied(residents, "Res_1B");
        bool done1C = isResidentSatisfied(residents, "Res_1C");

	// count how many reach 1 residents still need water
        int leftInReach1 = 0;
        if (!done1A) leftInReach1++;
        if (!done1B) leftInReach1++;
        if (!done1C) leftInReach1++;
        bool reach1done = (leftInReach1 == 0);

        // Check satisfaction status for Reach 2 residents
        bool done2A = isResidentSatisfied(residents, "Res_2A");
        bool done2B = isResidentSatisfied(residents, "Res_2B");

	// count how many reach 2 residents still need water
        int leftInReach2 = 0;
        if (!done2A) leftInReach2++;
        if (!done2B) leftInReach2++;
        bool reach2done = (leftInReach2 == 0);

        // feed reach 1 resident right away
        controlTurnout(ctrl, residents, "TO-1A", "Res_1A", true);
        controlTurnout(ctrl, residents, "TO-1B", "Res_1B", true);
        controlTurnout(ctrl, residents, "TO-1C", "Res_1C", true);

	// hold water in reach 1 until reach 1 is ready
        if (reach1done) 
        {
            ctrl->openGate("CHK-1", 1.0);
	}

	else if(leftInReach1 == 1)
	{
	    ctrl->setOpening("CHK-1", 0.50);
	}

	else
	{
	    ctrl->closeGate("CHK-1");
	}



	// control reach 2 turnouts
	bool allowreach2 = (reach1done || leftInReach2 == 1);
	controlTurnout(ctrl, residents, "TO-2A", "Res_2A", allowreach2);
	controlTurnout(ctrl, residents, "TO-2B", "Res_2B", allowreach2);
        

	// hold water in reach 2 until reach 2 is ready
	if(reach1done && reach2done)
        {
	    ctrl->openGate("CHK-2", 1.0);
	}

	else if(reach1done && leftInReach2 == 1)
	{
	    ctrl->setOpening("CHK-2", 0.55);
	}

	else
	{
	    ctrl->closeGate("CHK-2");
	}


	// control reach 3 turnout
	bool allowreach3 = (reach1done && (reach2done || leftInReach2 == 1));
	controlTurnout(ctrl, residents, "TO-3A", "Res_3A", allowreach3);


	manager.step();  // move the simulation forward by 1 time step
    }
}

