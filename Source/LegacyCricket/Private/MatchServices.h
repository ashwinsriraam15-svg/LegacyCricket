#pragma once

#include "Scorebook.h"

namespace Legacy::Cricket
{
// Planned adapters. All references are borrowed only for the call.
struct FTactics;
struct FIntent
{
    EDeliveryPlan Delivery;
    EShotPlan Shot;
    int Risk;
};
struct FTrajectory;
struct FFieldingEvent;
struct FPlayerAction;
struct FCameraEvent;
struct FReaction;
struct IPlayTimeline
{
    virtual ~IPlayTimeline() = default;
    virtual void Flight(const FTrajectory&) = 0;
    virtual void Fielding(const FFieldingEvent&) = 0;
    virtual void Action(const FPlayerAction&) = 0;
    virtual void Camera(const FCameraEvent&) = 0;
    virtual void React(const FReaction&) = 0;
};
struct FPlay;

struct IManagement
{
    virtual ~IManagement() = default;
    virtual void SelectTactics(const FMatch&, FTactics&) = 0;
};

struct ICricketAI
{
    virtual ~ICricketAI() = default;
    virtual void Decide(const FMatch&, const FTactics&, FIntent&) = 0;
};

struct ICricketPhysics
{
    virtual ~ICricketPhysics() = default;
    virtual void Resolve(const FIntent&, FPlay&) = 0;
};

struct FScoredPlay
{
    const FPlay& Play;
    FDelivery Delivery;
    FMatch After;
    std::uint64_t Sequence;
};

struct IGraphics
{
    virtual ~IGraphics() = default;
    virtual void Present(const FScoredPlay&) = 0;
};

struct IAnimation
{
    virtual ~IAnimation() = default;
    virtual void Animate(const FScoredPlay&) = 0;
};

struct IDialogue
{
    virtual ~IDialogue() = default;
    virtual void React(const FScoredPlay&) = 0;
};

struct IMatchStore
{
    virtual ~IMatchStore() = default;
    virtual bool Append(const FScoredPlay&) = 0;
};
}
