#ifndef GATE_CONTROLLER_H
#define GATE_CONTROLLER_H

#include <string>
#include <vector>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <iomanip>


class Gate;

class GateController {
public:
    enum class Role { CHECK_GATE, TURNOUT };

    struct ControlledGate {
        Gate* gate;
        Role role;
        double targetOpening; // [0.0, 1.0]
        double rampSpeed;     // Max opening change per second (0 for instant)
    };

private:
    std::vector<ControlledGate> gates;

    int findIndex(const std::string& gateId) const {
        for (size_t i = 0; i < gates.size(); ++i) {
            if (gates[i].gate && gates[i].gate->getId() == gateId) {
                return static_cast<int>(i);
            }
        }
        return -1;
    }

    static double normalize(double val) {
        double frac = (val > 1.0) ? (val / 100.0) : val;
        return std::clamp(frac, 0.0, 1.0);
    }

public:
    void addGate(Gate* gate, Role role, double initialOpening = 0.0, double rampSpeed = 0.05) {
        if (!gate) return;
        double init = normalize(initialOpening);
        gate->setOpening(init);
        gates.push_back(ControlledGate{gate, role, init, rampSpeed});
    }

    // Basic gate functions for the user to call
    bool openGate(const std::string& gateId, double opening = 1.0) {
        int idx = findIndex(gateId);
        if (idx < 0) return false;
        gates[idx].targetOpening = normalize(opening);
        return true;
    }

    bool closeGate(const std::string& gateId) {
        int idx = findIndex(gateId);
        if (idx < 0) return false;
        gates[idx].targetOpening = 0.0;
        return true;
    }

    bool setOpening(const std::string& gateId, double opening) {
        int idx = findIndex(gateId);
        if (idx < 0) return false;
        gates[idx].targetOpening = normalize(opening);
        return true;
    }

    bool adjustOpening(const std::string& gateId, double delta) {
        int idx = findIndex(gateId);
        if (idx < 0) return false;
        double d = (std::abs(delta) > 1.0) ? (delta / 100.0) : delta;
        gates[idx].targetOpening = std::clamp(gates[idx].targetOpening + d, 0.0, 1.0);
        return true;
    }

    double getOpening(const std::string& gateId) const {
        int idx = findIndex(gateId);
        if (idx < 0 || !gates[idx].gate) return 0.0;
        return gates[idx].gate->getOpening();
    }

    double getTargetOpening(const std::string& gateId) const {
        int idx = findIndex(gateId);
        if (idx < 0) return 0.0;
        return gates[idx].targetOpening;
    }

    const std::vector<ControlledGate>& getGates() const { return gates; }

    // Called by WaterManager each step to advance gate positions toward targetOpening
    void updateOpenings(double dt) {
        if (dt <= 0.0) return;
        for (auto& cg : gates) {
            if (!cg.gate) continue;
            double cur = cg.gate->getOpening();
            double diff = cg.targetOpening - cur;
            if (std::abs(diff) < 1e-9) {
                cg.gate->setOpening(cg.targetOpening);
                continue;
            }
            if (cg.rampSpeed <= 0.0) {
                cg.gate->setOpening(cg.targetOpening);
            } else {
                double stepMax = cg.rampSpeed * dt;
                cg.gate->setOpening(cur + std::clamp(diff, -stepMax, stepMax));
            }
        }
    }

    void printGateStates() const {
        std::cout << "--- Gates ---\n";
        for (const auto& cg : gates) {
            if (!cg.gate) continue;
            std::cout << "  " << std::setw(7) << std::left << cg.gate->getId()
                      << " | Cur: " << std::setw(3) << std::right << std::fixed
                      << std::setprecision(0) << (cg.gate->getOpening() * 100.0) << "%"
                      << " | Target: " << std::setw(3) << std::right
                      << (cg.targetOpening * 100.0) << "%\n";
        }
    }
};

#endif
