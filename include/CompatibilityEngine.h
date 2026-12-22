#pragma once
#include <string>
#include "CompatibilityRule.h"
using namespace std;

class CatalogManager;
class Product;

class CompatibilityEngine {
private:
    static const int TABLE_SIZE = 31;
    CompatibilityRule* table[TABLE_SIZE]; // Array of linked-list heads.
    const CatalogManager& catalog;
    string rulesFile;
    bool rulesLoaded;

    int hashPair(const string& categoryA, const string& categoryB) const;
    void clearTable(CompatibilityRule* heads[]);
    void insertRule(CompatibilityRule* heads[], CompatibilityRule* rule);
    bool readRule(const string& line, CompatibilityRule*& rule);
    string getSpecValue(const Product& product, const string& field) const;

    // An engine owns its nodes, so copying it would copy owning pointers.
    CompatibilityEngine(const CompatibilityEngine&) = delete;
    CompatibilityEngine& operator=(const CompatibilityEngine&) = delete;

public:
    CompatibilityEngine(const CatalogManager& catalog,
                        string file = "data/compatibility.dat");
    ~CompatibilityEngine();

    bool checkCompatibility(string idA, string idB,
                            string& reason) const;
    bool loadRules();
    bool saveRules();
    bool hasLoadedRules() const;
    void printTable() const;
};



/*
COMPATIBILITY MODULE - TERMINOLOGY

1. PRODUCT CATEGORIES

Processor   : The CPU (Central Processing Unit).
Motherboard : The main board that connects the computer's components.
RAM         : Random Access Memory; the computer's working memory.
Storage     : A storage device, such as an SSD, HDD or USB drive.
Graphics    : A graphics card containing a GPU (Graphics Processing Unit).
Power       : The PSU (Power Supply Unit).
Case        : The enclosure containing the computer's components.
Cooling     : A CPU cooler, such as an air cooler or liquid cooler.
Networking  : A network adapter, such as a PCIe card or USB adapter.
Display     : A monitor.
Peripherals : External devices, such as a keyboard or mouse.


2. PRODUCT IDENTIFICATION AND RULE FIELDS

productId : The identifier used to find a product in the store's catalog.
name      : The readable product name displayed to the user.
category  : The product type, such as "Processor" or "Motherboard".
specs     : The product's specification names and their stored values.

idA       : The catalog ID of the first selected product.
idB       : The catalog ID of the second selected product.

categoryA : The category on the left side of a compatibility rule.
categoryB : The category on the right side of a compatibility rule.
fieldA    : The specification to read from the categoryA product.
fieldB    : The specification to read from the categoryB product.
operation : The comparison to perform: EQ, GTE, CONTAINS,
            CONTAINS_ALL or INTERSECTS.



Rule file format:
    categoryA|categoryB|fieldA|operation|fieldB

Example:
    Case|Graphics|maxGpuLengthMm|GTE|lengthMm



3. COMPARISON OPERATIONS

EQ :
    Equal.
    Checks whether two values match after trimming surrounding spaces.
    Example: AM5 equals AM5.

GTE :
    Greater Than or Equal To.
    Checks whether the available numeric value is at least the
    required numeric value.
    Example: 320 >= 280.

CONTAINS :
    Checks whether a comma-separated list contains one exact item.
    Example: AM4,AM5 contains AM5.

CONTAINS_ALL :
    Checks whether a list contains every required item.
    Example: ATX24,CPU8,PCIE8 contains all of ATX24,CPU8.

INTERSECTS :
    Checks whether two lists share at least one item.
    Example: HDMI,DISPLAYPORT and HDMI share HDMI.


functions 
'hashPair :
    Calculates the bucket index for two product categories.

insertRule :
    Adds a rule node at the beginning of its bucket's chain.

clearTable :
    Deletes all dynamically allocated rule nodes.

readRule :
    Reads one five-field rule line and creates a rule node.

loadRules :
    Reads the rules file and builds the hash table.

saveRules :
    Writes the currently loaded rules to the rules file.

getSpecValue :
    Reads one specification value from a product.

checkCompatibility :
    Finds two products and applies all matching rules.
    Returns true only when at least one rule matches and all
    matching rules pass.

compare :
    Performs one rule's comparison using two specification values.

trim :
    Removes whitespace from the beginning and end of a string.

hasLoadedRules :
    Reports whether a valid rules file has been loaded.



printTable :
    Prints the nonempty buckets and the rules in their chains.







*****************************************************************************
(kol el 7agat el ba3d hena mesh moherm awwy 5aleet chatgpt yetala3ly el 7agat el bet7adid compatibility zay platform el cpu masalan bas le kol el 7agat ba2a)
********************************************************************************
4. PROCESSOR AND MEMORY SPECIFICATIONS 

socket :
    The CPU socket required by a processor or provided by a motherboard.
    Example: AM5.

cpuModel :
    The processor model identifier used in compatibility comparisons.
    This is separate from the product's catalog ID.

supportedCpuModels :
    The motherboard's declared list of supported processor models.
    The list should describe the configuration being checked,
    including the installed BIOS where relevant.

memoryType :
    The RAM generation.
    Example: DDR5.

capacityGb :
    The total capacity of one RAM product or kit, in gigabytes.
    A kit containing two 16 GB sticks has capacityGb = 32.

maxMemoryGb :
    The maximum RAM capacity supported by the motherboard,
    in gigabytes.

moduleCount :
    The number of physical RAM sticks in one purchased RAM kit.
    Example: 2.

memorySlots :
    The number of physical RAM slots on the motherboard.
    Example: 4.

Note:
    "Gb" in these field names means GB (gigabytes) in this project.
    moduleCount and memorySlots must be positive whole numbers.


5. CONNECTION AND DISPLAY SPECIFICATIONS

connectionProfile :
    The connection profile required by one product.
    Example: PCIE_X1.

connectionProfiles :
    The motherboard's list of supported connection profiles.
    Example: PCIE_X16,PCIE_X1,USB_A,USB_C.

displayOutputs :
    The video connection types available on a graphics card.
    Example: HDMI,DISPLAYPORT.

displayInputs :
    The video connection types accepted by a monitor.
    Example: HDMI.


6. POWER-SUPPLY SPECIFICATIONS

powerConnectors :
    The connector types provided by a power supply.
    Example: ATX24,CPU8,PCIE8,SATA_POWER.

requiredPowerConnectors :
    The connector types required by a component.
    Example: ATX24,CPU8.
    Use NONE when no separate PSU connector is required.

wattageW :
    The power supply's rated output in watts.
    Example: 650.

minPsuW :
    The graphics card's declared minimum recommended PSU rating,
    in watts.
    This is not the graphics card's own power consumption.

Important:
    Connector lists describe types, not quantities.
    Repeating PCIE8 twice does not make the program count two connectors.


7. CASE AND COOLING SPECIFICATIONS

formFactor :
    The physical format of a motherboard or power supply.
    Example: ATX.

supportedFormFactors :
    The motherboard form factors supported by the case.
    Example: ATX,MATX,ITX.

supportedPsuForms :
    The power-supply form factors supported by the case.
    Example: ATX.

lengthMm :
    The actual length of a component, in millimetres.
    Used for graphics cards and power supplies.

maxGpuLengthMm :
    The maximum graphics-card length allowed by the case.

maxPsuLengthMm :
    The maximum power-supply length allowed by the case.

supportedSockets :
    The processor sockets supported by the cooler's mounting hardware.
    Example: AM4,AM5.

coolingProfile :
    A label describing the cooler's declared installation profile.
    Example: AIR_155MM.

supportedCoolingProfiles :
    The cooling profiles declared as supported by the case.
    Example: AIR_155MM,LIQUID_240MM.


8. EXAMPLE VALUES AND LABELS

DEMO_CPU_A :
    A made-up processor model identifier used in the sample data.

DEMO_CPU_B :
    A second made-up processor model identifier.
    Replace demo identifiers with actual catalog model identifiers
    when entering real product specifications.

AM4 / AM5 :
    AMD processor socket names.

DDR5 :
    A generation of RAM technology.

ATX :
    A hardware form-factor label.
    Its meaning depends on whether it describes a motherboard or PSU.

MATX :
    The label used here for a Micro-ATX motherboard.

ITX :
    The label used here for a Mini-ITX motherboard.

PCIE_X16 :
    A PCI Express x16 connection profile.

PCIE_X1 :
    A PCI Express x1 connection profile.

USB_A :
    A USB Type-A connection.

USB_C :
    A USB Type-C connection.

SATA_2_5 :
    A SATA storage profile for a 2.5-inch drive.

SATA_3_5 :
    A SATA storage profile for a 3.5-inch drive.

M2_NVME_2280 :
    An M.2 NVMe storage profile using the 2280 size class.

USB_STORAGE :
    The generic USB-storage profile used by the sample data.

HDMI :
    An HDMI video connection.

DISPLAYPORT :
    A DisplayPort video connection.

ATX24 :
    A 24-pin main motherboard power connector.

CPU8 :
    An 8-pin CPU power connector.

PCIE8 :
    An 8-pin graphics-card power connector.

SATA_POWER :
    A SATA power connector.

AIR_155MM :
    A sample profile for an air cooler with a 155 mm height.

LIQUID_240MM :
    A sample profile for liquid cooling using a 240 mm radiator class.

NONE :
    A known empty list.
    For example, no separate PSU cable is required.
    An empty string instead means that information is missing.

Profile labels are compared as complete strings.
The program does not automatically decode dimensions or calculate
physical compatibility from the text inside a profile name.









*/