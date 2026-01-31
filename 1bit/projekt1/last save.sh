#!/bin/bash

# Help message
help() {
    echo "Usage: xtf [-h|--help] [FILTER] [COMMAND] USER LOG [LOG2 [...]]"
    echo ""
    echo "Options:"
    echo "  COMMAND can be one of:"
    echo "    list   Display records for the specified user."
    echo "    list-currency   Display a sorted list of currencies present in the records."
    echo "    status   Display the actual account balance grouped and sorted by currency."
    echo "    profit   Display the account balance with fictional profit included."
    echo ""
    echo "  FILTER can be a combination of:"
    echo "    -a DATETIME   Consider only records after the specified date and time."
    echo "    -b DATETIME   Consider only records before the specified date and time."
    echo "    -c CURRENCY   Consider only records for the specified currency."
    echo ""
    echo "  DAYTIME format: YYYY-MM-DD HH:MM:SS"
    echo ""
    echo "  -h or --help: Display this help message."
}

# variables
USER=""
FILE=""
CURRENCY=""
A_DATE=""
B_DATE=""

awk_command="awk -F ';'"

# this gone wrong
list_used_currency() {
    # filter datafrom file by username and print only currency (no duplicity alowed)
    grep -E "$USER" $FILE | cut -d ";" -f3 | sort -u -k1,1
}

list() {
    # filter data from file by username
    grep -E "$USER" $FILE | sort -u -t ';' -k3
}

list_currency() {
    # filter data from file by username and currency
    awk -v fw1="$USER" -v fw2="$CURRENCY" -F ';' '$1 ~ fw1 && $3 ~ fw2' $FILE | sort -u -t ';' -k3
}


# date 
# awk -F ';' '$2 > 10 {print $1, $2}' input.txt

# awk -F ';' -v user="$USER" -v currency="$CURRENCY" -v b_date="$B_DATE"-v a_date="$A_DATE" '$1 == user && z-v a_date="$A_DATE" '$1 == user && $3 == currency && $2 > a_date && $2 <b_date ' $FILE

status() {
    echo "status"
}

profit() {
    echo "profit"

}

# Switch
while [[ "$#" -gt 0 ]]; do
    case $1 in
    -h | --help)
        help
        exit 0
        ;;
    list)
        USER=$2
        FILE=$3
        list
        exit 0
        ;;
    list-currency)
        USER=$2
        FILE=$3
        list_used_currency
        exit 0
        ;;
    -c)
        CURRENCY=$2
        USER=$3
        FILE=$4
        list_currency
        exit 0
        ;;
    status)
        USER=$1
        FILE=$2
        status
        exit 0
        ;;
    profit)
        USER=$1
        FILE=$2
        profit
        exit 0
        ;;
    -b)
        B_DATE=$2
        shift 2
        ;;
    -a)
        A_DATE=$2
        shift 2
        ;;
    "")
        echo "Unknown option"
        help
        exit 1
        ;;
    *)
        USER=$1
        FILE=$2
        list
        exit 0
        ;;
    esac
done

