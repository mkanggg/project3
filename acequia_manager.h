#ifndef ACEQUIA_MANAGER_H
#define ACEQUIA_MANAGER_H

#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <queue>
#include <random>
#include <sstream>
#include <iomanip>
#include <iostream>

constexpr double GRAVITY = 9.81;


//Forward declarations
class Resident;
class WaterSource;
class Canal;


//Region Class representing a resident along the canal path. 
//Each resident has a particular water need that needs to be met
class Resident{


	public:
		std::string name;		//resident name
		double groundElevation; 
		double waterDemand;		//total volume needed
		double waterReceived;   //total volume delivered


		//default constructor
		Resident (std::string n, double elev, double demand)
		: name(n),
		groundElevation(elev),
		waterDemand(demand),
		waterReceived(0.0) {}

		double getElevation() const {return groundElevation;}

		void deliverWater(double volume)
		{
			if (volume > 0) waterReceived += volume;
		}

		bool isSatisfied() const { return waterReceived >= waterDemand;}
		const std::string& getName() const {return name;}
		

		void printStatus() const
		{
			std::cout <<"[Resident: " <<std::setw(10) <<std::left <<name <<"]"
			<<"Elev: " <<std::fixed <<std::setprecision(2) <<groundElevation <<" m | "
			<<"Receveived: " <<std::setprecision(1) <<waterReceived <<" / " <<waterDemand <<" m^3 "
			<<(isSatisfied() ? "[SATISFIED]" : "[NEEDING]") <<"\n";
		}

		double getDemand() const { return waterDemand; }
		double getReceived() const { return waterReceived; }
		//function for adding a new water source to a particular region
		//void addWaterSource(WaterSource *source);			
};



class WaterSource{
	public:
		std::string name;		//name of the water source (river OR gate)
		double elevation;
		double currentVolume;
		double maxCapacity;
		bool isRiver;
		double riverFlowRate;
		double remainingRiverBudget;

		//counters
		int overflow;
		int drought;
				

		WaterSource(std::string name, 
			double elev, 
			double vol, 
			double cap, 
			bool river = false, 
			double flowRate = 0.0, 
			double totalBudget= -1.0) 
		: name(name),
		elevation(elev),
		currentVolume(vol),
		maxCapacity(cap),
		isRiver(river),
		riverFlowRate(flowRate),
		remainingRiverBudget(totalBudget) {}

		virtual ~WaterSource() = default;

		virtual void printStatus() const {}

		//replenish discharge-drive river source for time step
		virtual void stepSupply(double dt)
		{
			if(!isRiver) return;
			double stepSupplyVol = riverFlowRate * dt;
			if(remainingRiverBudget >= 0.0)
			{
				stepSupplyVol = std::min(stepSupplyVol, remainingRiverBudget);
				remainingRiverBudget -= stepSupplyVol;
			}
			currentVolume += stepSupplyVol;
		}
		//extract up to requested Volume from available
		virtual double extractWater(double requestedVolume)
		{
			double available = std::max(0.0, currentVolume);
			double actual = std::min(available, std::max(0.0, requestedVolume));
			currentVolume -= actual;
			return actual;

		}
		//add water; returns overflow/spill volume
		virtual double addWater(double incomingVolume)
		{
			if (incomingVolume <= 0.0) return 0.0;
			if (isRiver)
			{
				currentVolume += incomingVolume;
				return 0.0;
			}
			double space = std::max(0.0, maxCapacity - currentVolume);
			double accepted = std::min(space, incomingVolume);
			currentVolume += accepted;
			return incomingVolume - accepted;
		}

		//
		virtual double getWaterSurfaceElevation() const
		{
			return elevation + getDepth();
		}

		//
		virtual double getDepth() const
		{
			if (maxCapacity <= 0.0) return 0.0;
			return std::max(0.0, currentVolume / maxCapacity);
		}

		double getElevation() const {return elevation;}
		double getVolume() const {return currentVolume;}
		double getMaxCapacity() const {return maxCapacity;}
		const std::string& getName() const {return name;}
};

//Canal Class representing a canal connecting regions
class Canal : public WaterSource{
	public:
		double length; 			//canal length segment
		double bottomWidth;  	//bottom width b (m)
		double sideSlope;		//side slope z
		double maxDepth;		//max depth (m)
		double downstreamElev; 	//bed elevation (est.)
		double manningN;		//roughness coefficient
		double seepageRate;		//fractional loss 
		double totalSpilled;

		//this is the max cap for the canal
		static double computeMaxCapacity(double len, double b, double z, double yMax)
		{
			return len * (b + z * yMax) * yMax;
		}


		
		//constructor
		Canal(std::string n, 
			double len, 
			double b, 
			double zSlope, 
			double yMax,
			double upstreamElev, 
			double downElev,
			double nRoughness = 0.025,
			double seepage = 0)
		: WaterSource(n,
			upstreamElev,
			0,
			computeMaxCapacity(len, b, zSlope, yMax),
			false,
			0.0,
			-1.0),
		length(len),
		bottomWidth(b),
		sideSlope(zSlope),
		maxDepth(yMax),
		downstreamElev(downElev),
		manningN(nRoughness),
		seepageRate(seepage),
		totalSpilled(0.0) {}

		//
		double getSlope() const
		{
			if (length <= 0.0) return 0.0;
			return std::max(0.0, (elevation - downstreamElev) / length);		
		}
		//overriding the getDepth() in watersource
		double getDepth() const override
		{
			if (currentVolume <= 0.0 || length <= 0.0) return 0.0;
			double area = currentVolume / length;
			double y = 0.0;
			if (std::abs(sideSlope) < 1e-9)
			{
				y = (bottomWidth > 0.0) ? (area / bottomWidth) : 0.0;	
			}
			else
			{
				double disc = bottomWidth * bottomWidth + 4.0 * sideSlope * area;
				y = (-bottomWidth + std::sqrt(std::max(0.0, disc))) / (2.0 * sideSlope);
			}
			return std::max(0.0, std::min(y, maxDepth));
		}

		//
		double getFlowArea(double y) const
		{
			return (bottomWidth + sideSlope * y) * y; 
		}

		//
		double getWettedPerimeter(double y) const
		{
			return bottomWidth + 2.0 * y * std::sqrt(1.0 + sideSlope * sideSlope);
		}

		//
		double getManningDischargeAtDepth(double y) const
		{
			if (y <= 0.0 || manningN <= 0.0) return 0.0;
			double slope = getSlope();
			if (slope <= 0.0) return 0.0;
			double area = getFlowArea(y);
			double wp = getWettedPerimeter(y);
			if (wp <= 0.0) return 0.0;
			double rh = area / wp;
			return (1.0 / manningN) * area * std::pow(rh, 2.0/3.0);
		}

		//
		double getMaxConveyance() const
		{
			return getManningDischargeAtDepth(maxDepth);
		}

		//
		double addWater(double incomingVolume) override
		{
			double spill = WaterSource::addWater(incomingVolume);
			totalSpilled += spill;
			return spill;
		}

		//
		void applyLosses(double dt)
		{
			double loss = currentVolume * seepageRate * dt;
			currentVolume = std::max(0.0, currentVolume - loss);
		}

		//
		void printStatus() const override
		{
			double y = getDepth();
			std::cout <<"[Canal: " <<std::setw(13) <<std::left <<name <<"] "
			<<"Depth: " <<std::fixed <<std::setprecision(2) <<y <<" /" <<maxDepth <<"m | "
			<<"Vol: " <<std::setprecision(1) <<currentVolume <<" / " <<maxCapacity <<"m^3 | "
			<<"CapQ: " <<getMaxConveyance() <<"m^3/s | "
			<<"Spilled: " <<totalSpilled <<"m^3\n";
		}

};

class Gate
{
	public:
		enum class Mode {CHECK_WEIR,CHECK_UNDERFLOW, TURNOUT};

		std::string id;
		Mode mode;
		double width;				//opening width
		double maxOpeningHeight; 	//max opnening height
		double crestOrSillElev;		//Weir crest elevation or turnout sill Elev
		double dischargeCoeff;		//discharge coefficient (0.62)
		double openingFraction;		//fraction between 0->1

		WaterSource* upstream;
		WaterSource* downstreamSource;
		Resident* downstreamResident;

		//constructors
		//source-tosource gate (check gate or lateral turnout)
		Gate(std::string gateId, 
			Mode m,
			double w,
			double hMax,
			double sillElev,
			double cd,
			WaterSource* up,
			WaterSource* down)
		: id(gateId),
		mode(m),
		width(w),
		maxOpeningHeight(hMax),
		crestOrSillElev(sillElev),
		dischargeCoeff(cd),
		openingFraction(0.0),
		upstream(up),
		downstreamSource(down),
		downstreamResident(nullptr) {}


		//source to resident turnout gate
		Gate(std::string gateId, 
			double w,
			double hMax,
			double sillElev,
			double cd,
			WaterSource* up,
			Resident* res)
		: id(gateId),
		mode(Mode::TURNOUT),
		width(w),
		maxOpeningHeight(hMax),
		crestOrSillElev(sillElev),
		dischargeCoeff(cd),
		openingFraction(0.0),
		upstream(up),
		downstreamSource(nullptr),
		downstreamResident(res) {}

		//
		void setOpening(double alpha)
		{
			openingFraction = std::clamp(alpha, 0.0, 1.0);
		}

		//
		double computeDischarge(double upSurfaceElev, double downSurfaceElev) const
		{
			if (openingFraction <= 0.0 || width <= 0.0) return 0.0;

			if (mode == Mode::CHECK_WEIR)
			{
				double effectiveCrest = crestOrSillElev + (1.0 - openingFraction) * maxOpeningHeight;
				double headOverCrest = upSurfaceElev - effectiveCrest;
				if (headOverCrest <= 0.0) return 0.0;
				return dischargeCoeff * (2.0/3.0) * std::sqrt(2.0 * GRAVITY) * width * std::pow(headOverCrest, 1.5);
			}

			if (mode == Mode::CHECK_UNDERFLOW)
			{
				double gateOpening = openingFraction * maxOpeningHeight;
				if (gateOpening <= 0.0) return 0.0;
				double head =std::max(0.0, upSurfaceElev - crestOrSillElev);
				if (head <= 0.0) return 0.0;
				double area = width * gateOpening;
				return dischargeCoeff * area * std::sqrt(2.0 * GRAVITY * head); 
			}

			double gateOpening = openingFraction * maxOpeningHeight;
			if (gateOpening <= 0.0) return 0.0;
			double effectiveHead = upSurfaceElev - std::max(crestOrSillElev, downSurfaceElev);
			if (effectiveHead <= 0.0) return 0.0;
			double area = width * gateOpening;
			return dischargeCoeff * area * std::sqrt(2.0 * GRAVITY * effectiveHead);
		}

		double transfer(double dt)
		{
			if(!upstream || openingFraction <= 0.0 || dt <= 0.0) return 0.0;

			double upSurf = upstream->getWaterSurfaceElevation();
			double downSurf = downstreamSource ? downstreamSource->getWaterSurfaceElevation()
			: (downstreamResident ? downstreamResident->getElevation() : upSurf - 1.0);

			double q = computeDischarge(upSurf, downSurf);
			if (q <= 0.0) return 0.0;

			double requestedVol = q * dt;
			double extracted = upstream->extractWater(requestedVol);

			if (downstreamSource)
			{
				double spill = downstreamSource->addWater(extracted);
				return extracted - spill;
			}
			if (downstreamResident)
			{
				downstreamResident->deliverWater(extracted);
				return extracted;
			}
			return 0.0;
		}

		const std::string& getId() const {return id;}
		double getOpening() const{return openingFraction; }
};


/*
class WeatherEvents
{

	public:
		int time; 	//this informs the time
		int waterChange; //this causes the water to change the waterSource level based on weather
		std::string weather; // this tells the user what the weather is
};
*/

#include "gate_controller.h"


//AcequiaManager class to manage the simulation
class WaterManager{
	private:
    	GateController* gateController = nullptr;
    	WaterSource* riverSource = nullptr;
 		Gate* headGate = nullptr;

    	std::vector<Canal*> canals;
    	std::vector<Resident*> residents;
    	std::vector<Gate*> flowGates; // Ordered: reach turnouts before downstream check gate

	    double dt = 10.0;
    	int maxSteps = 100;
    	double simTime = 0.0;
    	int stepCount = 0;

    	double totalSeepageLoss = 0.0;
    	double totalSpillVolume = 0.0;	

    	void cleanup() 
    	{
        	for (Gate* g : flowGates) 
        	{
            	delete g;
        	}
        	flowGates.clear();

	        delete headGate;
    	    headGate = nullptr;

        	for (Resident* r : residents) 
        	{
            	delete r;
        	}
        	residents.clear();

        	for (Canal* c : canals) 
        	{
            	delete c;
        	}
        	canals.clear();

	        delete riverSource;
    	    riverSource = nullptr;
    	}

    	void resetCounters() 
    	{
        	simTime = 0.0;
        	stepCount = 0;
        	totalSeepageLoss = 0.0;
        	totalSpillVolume = 0.0;
    	}
	public:
		
		WaterManager(GateController* ctrl, double timeStep = 10.0, int stepLimit = 100)
        : gateController(ctrl), dt(timeStep), maxSteps(stepLimit) {}

    	~WaterManager() 
    	{
       	 cleanup();
    	}

    	// Prevent accidental shallow pointer copy/double-delete
    	WaterManager(const WaterManager&) = delete;
    	WaterManager& operator=(const WaterManager&) = delete;

    	
    	//help functions for initialization
   		void initializeRiver(double lowWaterFactor = 0.45, double riverElev = 100.75) 
   		 {
        	delete riverSource;
        	riverSource = nullptr;

        	double refQ = canals.empty() ? 4.0 : canals.front()->getMaxConveyance();
        	double estQ = std::max(0.5, refQ * lowWaterFactor);
        	double bufferVol = std::max(100.0, estQ * dt * 20.0);

        	riverSource = new WaterSource(
            "Estimated_River", riverElev, bufferVol, bufferVol * 2.0, true, estQ, -1.0);
    	}

    	void initializeCanals() 
    	{
        	for (Canal* c : canals) 	
        	{
            	delete c;
        	}
        	canals.clear();

	        // Measured canal dimensions: len=150m(projected), b=0.9(estimated from data), z=0.83 (est. from field data), 
	        //yMax=1.37 (est. from field data), n=0.025 (est. based on canal floor), seepage=0.0002 (this can be zero too)
    	    canals.push_back(new Canal("Reach_1", 150.0, 0.9, 0.83, 1.37, 100.20, 100.11, 0.025, 0.0002));
        	canals.push_back(new Canal("Reach_2", 150.0, 0.9, 0.83, 1.37, 100.11, 100.02, 0.025, 0.0002));
        	canals.push_back(new Canal("Reach_3", 150.0, 0.9, 0.83, 1.37, 100.02, 99.93,  0.025, 0.0002));
    	}

    	void addResidentTurnout(const std::string& turnoutId,
                            const std::string& residentName,
                            Canal* reach,
                            double resElev,
                            double demand,
                            double sillElev = 100.15,
                            double initialOpen = 0.0,
                            double rampSpeed = 0.08) 
    	{
        	if (!reach) return;

	        Resident* res = new Resident(residentName, resElev, demand);
    	    residents.push_back(res);

        	// Turnout dimensions from field data est.: w=0.6, h=0.6, cd=0.62 (estimated)
        	Gate* toGate = new Gate(turnoutId, 0.6, 0.6, sillElev, 0.62, reach, res);
        	flowGates.push_back(toGate);

	        if (gateController) 
	        {
    	        gateController->addGate(toGate, GateController::Role::TURNOUT, initialOpen, rampSpeed);
        	}
   		}

    	void addCheckGate(const std::string& gateId,
                      Canal* upstream,
                      Canal* downstream,
                      double sillElev,
                      double initialOpen = 0.45,
                      double rampSpeed = 0.08) 
    	{
        	if (!upstream || !downstream) return;

        	// Check gate dimensions from measurement: w=2.0, h=1.2, cd=0.62
        	Gate* chk = new Gate(gateId, Gate::Mode::CHECK_WEIR, 2.0, 1.2, sillElev, 0.62, upstream, downstream);
        	flowGates.push_back(chk);

        	if (gateController) 
        	{
           	 gateController->addGate(chk, GateController::Role::CHECK_GATE, initialOpen, rampSpeed);
        	}
    	}

    	void initializeGatesAndResidents(double perResidentDemand = 110.0) 
    	{
        	for (Gate* g : flowGates) 
        	{
            	delete g;
        	}
        	flowGates.clear();

	        for (Resident* r : residents) 
	        {
    	        delete r;
        	}
	        residents.clear();

    	    delete headGate;
        	headGate = nullptr;

	        if (canals.size() < 3 || !riverSource) return;

    	    // Intake headgate from estimated river into Reach_1
        	headGate = new Gate("HG-0", Gate::Mode::CHECK_UNDERFLOW, 2.0, 1.2, 100.20, 0.62,
                            riverSource, canals[0]);
        	headGate->setOpening(0.70);

        	// Reach_1: 3 turnouts before CHK-1
        	addResidentTurnout("TO-1A", "Res_1A", canals[0], 99.85, perResidentDemand, 100.15, 0.0);
        	addResidentTurnout("TO-1B", "Res_1B", canals[0], 99.83, perResidentDemand, 100.15, 0.0);
       	 	addResidentTurnout("TO-1C", "Res_1C", canals[0], 99.81, perResidentDemand, 100.15, 0.0);
        	addCheckGate("CHK-1", canals[0], canals[1], 100.11, 0.45);

       		// Reach_2: 2 turnouts before CHK-2
        	addResidentTurnout("TO-2A", "Res_2A", canals[1], 99.75, perResidentDemand, 100.15, 0.0);
        	addResidentTurnout("TO-2B", "Res_2B", canals[1], 99.72, perResidentDemand, 100.15, 0.0);
        	addCheckGate("CHK-2", canals[1], canals[2], 100.02, 0.50);

        	// Reach_3: 1 downstream turnout
        	addResidentTurnout("TO-3A", "Res_3A", canals[2], 99.60, perResidentDemand, 100.15, 0.0);
    	}

    	// Full one-call simulation initialization for low-water conservation
    	void initializeSimulation(double lowWaterFactor = 0.45, double perResidentDemand = 110.0) 
    	{
        	resetCounters();
        	initializeCanals();
        	initializeRiver(lowWaterFactor, 100.75);
        	initializeGatesAndResidents(perResidentDemand);
    	}

    	const WaterSource* getRiver() const { return riverSource; }
    	const std::vector<Resident*>& getResidents() const { return residents; }

		void printInitialState() const 
		{
    		std::cout << "=== Initial Simulation State ===\n";
    		std::cout << "Time Step (dt): " << dt << " s | Max Steps: " << maxSteps << "\n";

		    if (riverSource) {
        		std::cout << "[River: " << riverSource->getName() << "] "
                  << "Elev: " << riverSource->getElevation() << " m | "
                  << "Vol: " << riverSource->getVolume() << " / " << riverSource->getMaxCapacity() << " m^3\n";
    		}

    		for (const Canal* c : canals) {
        		if (c) c->printStatus();
    		}

    		for (const Resident* r : residents) {
        		if (r) r->printStatus();
    		}
		}

    	// --- Accessors, Stepping & Scoring ---

   		GateController* getController() { return gateController; }
   	 	const GateController* getController() const { return gateController; }
    	double getTimeStep() const { return dt; }
    	int getMaxSteps() const { return maxSteps; }
    	double getSimTime() const { return simTime; }
    	int getStepCount() const { return stepCount; }
    	bool hasStepsRemaining() const { return stepCount < maxSteps; }
    	double getTotalSeepageLoss() const { return totalSeepageLoss; }


    	bool allResidentsSatisfied() const 
    	{
        	if (residents.empty()) return false;
        	for (const Resident* r : residents) 
        	{
            	if (r && !r->isSatisfied()) return false;
        	}
        	return true;
    	}

    	double getTotalUnmetDemand() const 
    	{
        	double unmet = 0.0;
        	for (const Resident* r : residents) 
        	{
            	if (r) 
            	{
                	unmet += std::max(0.0, r->getDemand() - r->getReceived());
            	}
        	}
        	return unmet;
    	}

    	double computeScore(double spillPenalty = 2.0,
                        double seepagePenalty = 0.25,
                        double stepPenalty = 0.5) const 
    	{
        	double satisfiedBonus = allResidentsSatisfied() ? 1000.0 : 0.0;
        	return satisfiedBonus
            	- getTotalUnmetDemand()
             	- (spillPenalty * totalSpillVolume)
             	- (seepagePenalty * totalSeepageLoss)
             	- (stepPenalty * stepCount);
    	}

    	void step() 
    	{
        	if (dt <= 0.0) return;

        	if (gateController) 
        	{
            	gateController->updateOpenings(dt);
        	}
        	if (riverSource) 
        	{
            	riverSource->stepSupply(dt);
        	}
        	if (headGate) 
        	{
            	headGate->transfer(dt);
        	}
        	for (Gate* g : flowGates) 
        	{
            	if (g) 
            	{
                	g->transfer(dt);
            	}
        	}
        	for (Canal* c : canals) 
        	{
            	if (!c) continue;
            	double beforeVol = c->getVolume();
            	c->applyLosses(dt);
            	double afterVol = c->getVolume();
            	totalSeepageLoss += std::max(0.0, beforeVol - afterVol);
        	}

        	simTime += dt;
        	++stepCount;
    	}	

    	void printNetworkReport() const 
    	{
        	std::cout << "\n=== Step " << stepCount << " (t = " << simTime << " s) ===\n";
        	for (const Canal* c : canals) 
        	{
            	if (c) c->printStatus();
        	}
        	for (const Resident* r : residents) 
        	{
            	if (r) r->printStatus();
        	}
        	std::cout << "Seepage Loss: " << totalSeepageLoss << " m^3 | Score: " << computeScore() << "\n";
    	}
};

//Function to be implemented by students

void solveProblems(WaterManager& manager);



#endif
