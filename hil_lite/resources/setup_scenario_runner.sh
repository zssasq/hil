#!/bin/bash

set -e -u

# Carla Root
if [ -d "/opt/carla-simulator" ]; then
    CARLA_ROOT="/opt/carla-simulator"
fi

max_attempts=3
attempts=0

while true; do
    read -p "Please enter the CARLA_ROOT path (or press Enter to use the default: ${CARLA_ROOT}): " input_path

    if [ -z "$input_path" ] && [ -n "$CARLA_ROOT" ]; then
        break
    fi

    if [ -n "$input_path" ]; then
        if [ -d "$input_path" ]; then
            CARLA_ROOT="$input_path"
            break
        else
            echo "Directory does not exist. Please try again."

        fi
    fi

    attempts=$((attempts + 1))

    if [ "$attempts" -ge "$max_attempts" ]; then
        echo "Too many invalid attempts. Exiting."
        exit 1
    fi
done


# Scenario Runner root
read -p "Please input secnario runner install dir (or press Enter to use the default: $HOME/ws):" input_path
SCENARIO_RUNNER_DIR=${input_path:-$HOME/ws}
mkdir -p "${SCENARIO_RUNNER_DIR}"


SCENARIO_RUNNER_ROOT="${SCENARIO_RUNNER_DIR}/scenario_runner"
pushd  $SCENARIO_RUNNER_DIR
    git clone --branch v0.9.15 --single-branch https://github.com/carla-simulator/scenario_runner.git
popd 


echo "ENV Variables: "
echo -e "\tCARLA_ROOT is : $CARLA_ROOT"
echo -e "\tSCENARIO_RUNNER_ROOT is: $SCENARIO_RUNNER_ROOT"


if [[ "$SHELL" == *"zsh" ]]; then
    SHELL_CONFIG="$HOME/.zshrc"
else
    SHELL_CONFIG="$HOME/.bashrc"
fi

function update_shell_config {
    local var_name=$1
    local var_value=$2

    if grep -q "^export $var_name=" "$SHELL_CONFIG"; then
        echo "$var_name is already set in $SHELL_CONFIG."
    else
        echo "$var_name is not set. Adding to $SHELL_CONFIG..."
        echo "export $var_name=\"$var_value\"" >> "$SHELL_CONFIG"
        echo "$var_name has been added to $SHELL_CONFIG."
    fi
}

echo "### scenraio runner config" >> "$SHELL_CONFIG"
update_shell_config "CARLA_ROOT" "${CARLA_ROOT}"
update_shell_config "SCENARIO_RUNNER_ROOT" "${SCENARIO_RUNNER_ROOT}"

echo 'export PYTHONPATH=$PYTHONPATH:${CARLA_ROOT}/PythonAPI/carla' >> "$SHELL_CONFIG"
echo "### scenraio runner config" >> "$SHELL_CONFIG"
