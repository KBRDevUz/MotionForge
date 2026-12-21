#pragma once
#include "WeightPaintCore.hpp"
#include <deque>
#include <map>
#include <utility>

namespace MotionForge::WeightPaint
{
// A brush drag is one atomic command. Keep only changed rows, not an entire
// mesh per mouse motion; large bulk edits retain a bounded history.
class Session
{
public:
    struct Change
    {
        std::size_t corner;
        Row before,after;
    };
    using Command=std::vector<Change>;
    static constexpr std::size_t HistoryRows=480000;
    static constexpr std::size_t HistoryCommands=32;
    Mesh mesh;
private:
    std::deque<Command> undoStack,redoStack;
    std::map<std::size_t,Row> original;
    std::size_t undoRows=0;
    bool active=false;
    static bool equal(const Row& a,const Row& b)
    {
        if(a.size()!=b.size())return false;
        for(std::size_t i=0;i<a.size();++i)
            if(a[i].bone!=b[i].bone||std::abs(a[i].weight-b[i].weight)>1e-12)return false;
        return true;
    }
    void trim()
    {
        while(undoStack.size()>HistoryCommands||undoRows>HistoryRows)
        {
            undoRows-=undoStack.front().size();
            undoStack.pop_front();
        }
    }
    void remember(std::size_t corner)
    {
        Rig::check(active&&corner<mesh.rows.size(),"No active weight edit");
        if(!original.count(corner)) original.emplace(corner,mesh.rows[corner]);
    }
public:
    explicit Session(Mesh source):mesh(std::move(source)){}
    bool canUndo()const{return !undoStack.empty();}
    bool canRedo()const{return !redoStack.empty();}
    bool editing()const{return active;}
    void begin()
    {
        if(active)return;
        original.clear();
        active=true;
    }
    void rememberGroup(std::size_t group)
    {
        Rig::check(group<mesh.members.size(),"Invalid paint group");
        for(auto corner:mesh.members[group])remember(corner);
    }
    void brush(const std::vector<std::pair<std::size_t,double>>& hits,std::size_t bone,Mesh::Mode mode)
    {
        Rig::check(active,"Begin a brush drag first");
        for(auto hit:hits) if(hit.second>0)rememberGroup(hit.first);
        mesh.stroke(hits,bone,mode);
    }
    template<typename Operation>
    bool bulk(Operation operation)
    {
        Rig::check(!active,"Finish the current brush stroke");
        begin();
        try
        {
            for(std::size_t i=0;i<mesh.rows.size();++i)remember(i);
            operation(mesh);
            return finish();
        }
        catch(...)
        {
            cancel();
            throw;
        }
    }
    bool finish()
    {
        if(!active)return false;
        Command changes;
        for(auto& entry:original)
            if(!equal(entry.second,mesh.rows[entry.first]))
                changes.push_back({entry.first,std::move(entry.second),mesh.rows[entry.first]});
        original.clear();active=false;
        if(changes.empty())return false;
        redoStack.clear();
        undoRows+=changes.size();
        undoStack.push_back(std::move(changes));
        trim();
        return true;
    }
    void cancel()
    {
        if(!active)return;
        for(auto& entry:original)mesh.rows[entry.first]=std::move(entry.second);
        original.clear();active=false;
    }
    bool undo()
    {
        if(active||undoStack.empty())return false;
        Command command=std::move(undoStack.back());
        undoStack.pop_back();undoRows-=command.size();
        for(const auto& change:command)mesh.rows[change.corner]=change.before;
        redoStack.push_back(std::move(command));
        return true;
    }
    bool redo()
    {
        if(active||redoStack.empty())return false;
        Command command=std::move(redoStack.back());redoStack.pop_back();
        for(const auto& change:command)mesh.rows[change.corner]=change.after;
        undoRows+=command.size();undoStack.push_back(std::move(command));trim();
        return true;
    }
};
}
