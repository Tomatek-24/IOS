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
XTF_PROFIT=20

c_filter() {
    awk -v user="$USER" -v currency= "$CURRENCY" -F ';' '$1 == user && currency == $3' $FILE | cut -d ";" -f3 | sort -u -k1,1
    #awk -v currency="$CURRENCY" - F ';' '$3 == currency' $FILE
}

list() {
    # filter data from file by username
    awk -v user="$USER" -F ';' '$1 == user' $FILE | sort -u -t ';' -k3
}

list_currency() {
    # filter data from file by username and currency
    awk -v fw1="$USER" -v fw2="$CURRENCY" -F ';' '$1 == fw1 && $3 == fw2' $FILE | sort -u -t ';' -k3
}

status() {
    awk -v user="$USER" -F ';' '$1 == user {sum[$3] += $4} END {for (currency in sum) print currency " : " sum[currency]}' $FILE | sort -t ';' -k3
}

profit() {
    awk -v user="$USER" -v xtf_profit="$XTF_PROFIT" -F ';' '$1 == user {if ($4 > 0) sum[$3] += $4 * (xtf_profit / 100 + 1); else sum[$3] += $4} END {for (currency in sum) print currency " : " sum[currency]}' $FILE | sort -t ';' -k3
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
        list_currency
        exit 0
        ;;
    -c)
        CURRENCY=$2
        c_filter
        shift 2
        ;;
    status)
        USER=$2
        FILE=$3
        status
        exit 0
        ;;
    profit)
        USER=$2
        FILE=$3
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
