import json
def edit_current_json(path):
    # set up the file
    with open("data.json", "r", encoding="utf-8") as file:
        data = json.load(file)

    # basic example of modifying the dict. when we modify it, we can simply dump it back into the json file
    data["name"] = "Maya Lin"       # update an existing key
    data["scores"].append(98)      # modify a nested list
    data["role"] = "student"       # add a new key
    data.pop("active", None)       # remove a key safely

def create_new_json(path):
    # set up the file
    file = open(path, "w+")
