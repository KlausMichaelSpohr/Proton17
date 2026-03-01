
# Python script to generate a 200x180 matrix where each entry in a row is the column number
# and save it to a file named "MatrixTest.dat"

# Define the dimensions of the matrix
rows = 200
cols = 180

# Open the file for writing
with open("MatrixTest.dat", "w") as f:
    # Loop through each row
    for _ in range(rows):
        # Write a row with column numbers (1 to 180), separated by spaces
        f.write(" ".join(f"{col:.5f}" for col in range(1, cols + 1)) + "\n")

