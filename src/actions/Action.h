#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

// Plain std: no PCH, F4SE or CommonLibF4, so the unit tests compile it by itself.

namespace cheats_tools::actions
{
    /**
     * How the panel treats an action (design: features.md, Operation classes): what the front page lists, what Reset
     * puts back, and what asks for a confirmation first.
     */
    enum class ActionClass : std::uint8_t
    {
        ReadOnly,
        Temporary,
        Restorable,
        Persistent,
        Destructive,
    };

    /**
     * A form by its plugin's file name and its form ID within that plugin, so it survives a load-order change.
     */
    struct FormRef
    {
        std::string plugin;
        std::uint32_t localId = 0;

        bool operator==(const FormRef&) const = default;
    };

    /**
     * A value an action takes as a parameter or gives back in its result's data.
     */
    using Value = std::variant<bool, int, float, std::string, FormRef>;

    /**
     * The type of a parameter: the index of its alternative in `Value`.
     */
    enum class ParamType : std::uint8_t
    {
        Bool,
        Int,
        Float,
        String,
        Form,
    };

    /**
     * A parameter an action takes. One with no default is required.
     */
    struct ParamDef
    {
        std::string name;
        ParamType type = ParamType::Int;
        std::optional<Value> defaultValue;
    };

    /**
     * The parameters given to a run, by name, before they are checked against the action's.
     */
    using ParamValues = std::map<std::string, Value>;

    /**
     * The parameters an action's handler gets: every one it defines, checked and of its type, the defaults filled in.
     * A getter of a name the action does not define, or of another type, throws: that is a bug in the action.
     */
    class Params
    {
    public:
        Params() = default;

        explicit Params(ParamValues values)
            : _values(std::move(values))
        {}

        [[nodiscard]] bool getBool(const std::string& name) const
        {
            return std::get<bool>(_values.at(name));
        }

        [[nodiscard]] int getInt(const std::string& name) const
        {
            return std::get<int>(_values.at(name));
        }

        [[nodiscard]] float getFloat(const std::string& name) const
        {
            return std::get<float>(_values.at(name));
        }

        [[nodiscard]] const std::string& getString(const std::string& name) const
        {
            return std::get<std::string>(_values.at(name));
        }

        [[nodiscard]] const FormRef& getForm(const std::string& name) const
        {
            return std::get<FormRef>(_values.at(name));
        }

        [[nodiscard]] const ParamValues& values() const
        {
            return _values;
        }

    private:
        ParamValues _values;
    };

    enum class ResultStatus : std::uint8_t
    {
        Done,
        Failed,
        Refused,
        Pending,
    };

    /**
     * What a run did. The message is the sentence the help line shows; the data are named values for devbench.
     * Failed is an error on the way; Refused is a run the action declined, as an unsafe target or a bad parameter.
     * Pending is a run waiting for a save the game writes on a later frame: the registry finishes it once the save is
     * done, with the result `onSaved` gives then.
     */
    struct ActionResult
    {
        ResultStatus status = ResultStatus::Done;
        std::string message;
        std::vector<std::pair<std::string, Value>> data;

        // Pending only: the name of the save waited for, and the result once it is done
        std::string awaitedSave;
        std::function<ActionResult()> onSaved;

        [[nodiscard]] bool isDone() const
        {
            return status == ResultStatus::Done;
        }

        static ActionResult done(std::string message)
        {
            return { .status = ResultStatus::Done, .message = std::move(message) };
        }

        static ActionResult failed(std::string message)
        {
            return { .status = ResultStatus::Failed, .message = std::move(message) };
        }

        static ActionResult refused(std::string message)
        {
            return { .status = ResultStatus::Refused, .message = std::move(message) };
        }

        static ActionResult pending(std::string message, std::string save, std::function<ActionResult()> onSaved)
        {
            return { .status = ResultStatus::Pending, .message = std::move(message), .awaitedSave = std::move(save), .onSaved = std::move(onSaved) };
        }
    };

    /**
     * An operation of the mod, registered once and run the same way from a row, a favorite, Run again and devbench.
     * Its id is dotted by area (`player.godMode`, `items.add`), and the panel's strings are found by it.
     * A temporary action also tells whether it is on, as the game has it now, and turns itself off for Reset.
     * One that saves the game answers Pending until the save is done, and says so with `awaitsSave`.
     */
    struct Action
    {
        std::string id;
        ActionClass actionClass = ActionClass::ReadOnly;
        std::vector<ParamDef> params;
        std::function<ActionResult(const Params&)> run;
        bool awaitsSave = false;

        // Temporary only
        std::function<bool()> isOn;
        std::function<ActionResult()> turnOff;
    };
}
