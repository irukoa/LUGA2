#include "src/Core/Core.h"
#include "src/MAC/MultidimensionalArrayContainers.h"
#include "src/TBCI/TightBindingCrystalInterpolation.h"

struct LUGA2_TBCrystal {
  LUGA2_MAC      *DirectLatticeSpec;
  double         *DirectLattice;
  LUGA2_MAC      *SiteCoordsSpec;
  long int       *SiteCoords;
  LUGA2_MAC      *HamiltonianSpec;
  double complex *Hamiltonian;
  LUGA2_MAC      *PositionOpSpec;
  double complex *PositionOp;
  size_t          Dimensionality;
  size_t          SiteCount;
  size_t          BandCount;
};

// Unsafe routine. Does not check Crystal for NULL. Acceptable because caller
// verifies.
const double *
LUGA2_TBCI_InternalGetDirectLatticePtr(const LUGA2_TBCrystal *Crystal) {
  return Crystal->DirectLattice;
}

// Unsafe routine. Does not check Crystal for NULL. Acceptable because caller
// verifies.
const long int *
LUGA2_TBCI_InternalGetSiteCoordsPtr(const LUGA2_TBCrystal *Crystal) {
  return Crystal->SiteCoords;
}

// Unsafe routine. Does not check Crystal for NULL. Acceptable because caller
// verifies.
const double complex *
LUGA2_TBCI_InternalGetTBHamiltonianPtr(const LUGA2_TBCrystal *Crystal) {
  return Crystal->Hamiltonian;
}

// Unsafe routine. Does not check Crystal for NULL. Acceptable because caller
// verifies.
const double complex *
LUGA2_TBCI_InternalGetPositionOpPtr(const LUGA2_TBCrystal *Crystal) {
  return Crystal->PositionOp;
}

void LUGA2_FreeTBCrystal(LUGA2_TBCrystal **CrystalReference) {
  if (!CrystalReference) {
    return;
  }
  if (*CrystalReference) {
    LUGA2_Core_Free((*CrystalReference)->PositionOp);
    LUGA2_FreeMAC(&((*CrystalReference)->PositionOpSpec));
    LUGA2_Core_Free((*CrystalReference)->Hamiltonian);
    LUGA2_FreeMAC(&((*CrystalReference)->HamiltonianSpec));
    LUGA2_Core_Free((*CrystalReference)->SiteCoords);
    LUGA2_FreeMAC(&((*CrystalReference)->SiteCoordsSpec));
    LUGA2_Core_Free((*CrystalReference)->DirectLattice);
    LUGA2_FreeMAC(&((*CrystalReference)->DirectLatticeSpec));
    LUGA2_Core_Free((*CrystalReference));
    *CrystalReference = NULL;
  }
}

LUGA2_TBCrystal *LUGA2_NewTBCrystal(const size_t Dimensionality,
                                    const size_t SiteCount,
                                    const size_t BandCount) {
  LUGA2_TBCrystal *Crystal = NULL;
  size_t           Size, i;

  bool AllocatedCrystal           = false;
  bool AllocatedDirectLatticeSpec = false;
  bool AllocatedDirectLattice     = false;
  bool AllocatedSiteCoordsSpec    = false;
  bool AllocatedSiteCoords        = false;
  bool AllocatedHamiltonianSpec   = false;
  bool AllocatedHamiltonian       = false;
  bool AllocatedPositionOpSpec    = false;

  if (Dimensionality == 0) {
    return NULL;
  }
  if (BandCount == 0) {
    return NULL;
  }
  if (SiteCount == 0) {
    return NULL;
  }
  Crystal = (LUGA2_TBCrystal *)LUGA2_Core_Malloc(sizeof(LUGA2_TBCrystal));
  if (!Crystal) {
    goto cleanup;
  }
  AllocatedCrystal = true;

  Crystal->DirectLatticeSpec = NULL;
  Crystal->DirectLattice     = NULL;
  Crystal->SiteCoordsSpec    = NULL;
  Crystal->SiteCoords        = NULL;
  Crystal->HamiltonianSpec   = NULL;
  Crystal->Hamiltonian       = NULL;
  Crystal->PositionOpSpec    = NULL;
  Crystal->PositionOp        = NULL;

  // Direct lattice.
  Crystal->DirectLatticeSpec = (LUGA2_MAC *)LUGA2_NewMAC(
      2, (const size_t[]){Dimensionality, Dimensionality}, LUGA2_COLUMN_MAJOR);
  if (!Crystal->DirectLatticeSpec) {
    goto cleanup;
  }
  AllocatedDirectLatticeSpec = true;
  if (LUGA2_Core_MulOverflow(
          LUGA2_MACGetElementCount(Crystal->DirectLatticeSpec), sizeof(double),
          &Size)) {
    goto cleanup;
  }
  Crystal->DirectLattice = (double *)LUGA2_Core_Malloc(Size);
  if (!Crystal->DirectLattice) {
    goto cleanup;
  }
  AllocatedDirectLattice = true;
  for (i = 0; i < LUGA2_MACGetElementCount(Crystal->DirectLatticeSpec); i++) {
    Crystal->DirectLattice[i] = 0;
  }

  // Site coordinates.
  Crystal->SiteCoordsSpec = (LUGA2_MAC *)LUGA2_NewMAC(
      2, (const size_t[]){Dimensionality, SiteCount}, LUGA2_COLUMN_MAJOR);
  if (!Crystal->SiteCoordsSpec) {
    goto cleanup;
  }
  AllocatedSiteCoordsSpec = true;
  if (LUGA2_Core_MulOverflow(LUGA2_MACGetElementCount(Crystal->SiteCoordsSpec),
                             sizeof(long int), &Size)) {
    goto cleanup;
  }
  Crystal->SiteCoords = (long int *)LUGA2_Core_Malloc(Size);
  if (!Crystal->SiteCoords) {
    goto cleanup;
  }
  AllocatedSiteCoords = true;
  for (i = 0; i < LUGA2_MACGetElementCount(Crystal->SiteCoordsSpec); i++) {
    Crystal->SiteCoords[i] = (long int)0;
  }

  // Hamiltonian
  Crystal->HamiltonianSpec = (LUGA2_MAC *)LUGA2_NewMAC(
      3, (const size_t[]){SiteCount, BandCount, BandCount}, LUGA2_COLUMN_MAJOR);
  if (!Crystal->HamiltonianSpec) {
    goto cleanup;
  }
  AllocatedHamiltonianSpec = true;
  if (LUGA2_Core_MulOverflow(LUGA2_MACGetElementCount(Crystal->HamiltonianSpec),
                             sizeof(double complex), &Size)) {
    goto cleanup;
  }
  Crystal->Hamiltonian = (double complex *)LUGA2_Core_Malloc(Size);
  if (!Crystal->Hamiltonian) {
    goto cleanup;
  }
  AllocatedHamiltonian = true;
  for (i = 0; i < LUGA2_MACGetElementCount(Crystal->HamiltonianSpec); i++) {
    Crystal->Hamiltonian[i] = (double complex)0;
  }

  // Berry connection.
  Crystal->PositionOpSpec = (LUGA2_MAC *)LUGA2_NewMAC(
      4, (const size_t[]){SiteCount, BandCount, BandCount, Dimensionality},
      LUGA2_COLUMN_MAJOR);
  if (!Crystal->PositionOpSpec) {
    goto cleanup;
  }
  AllocatedPositionOpSpec = true;
  if (LUGA2_Core_MulOverflow(LUGA2_MACGetElementCount(Crystal->PositionOpSpec),
                             sizeof(double complex), &Size)) {
    goto cleanup;
  }
  Crystal->PositionOp = (double complex *)LUGA2_Core_Malloc(Size);
  if (!Crystal->PositionOp) {
    goto cleanup;
  }
  for (i = 0; i < LUGA2_MACGetElementCount(Crystal->PositionOpSpec); i++) {
    Crystal->PositionOp[i] = (double complex)0;
  }

  // Specifiers.
  Crystal->Dimensionality = Dimensionality;
  Crystal->SiteCount      = SiteCount;
  Crystal->BandCount      = BandCount;

  return Crystal;

cleanup:
  if (AllocatedPositionOpSpec)
    LUGA2_FreeMAC(&(Crystal->PositionOpSpec));
  if (AllocatedHamiltonian)
    LUGA2_Core_Free(Crystal->Hamiltonian);
  if (AllocatedHamiltonianSpec)
    LUGA2_FreeMAC(&(Crystal->HamiltonianSpec));
  if (AllocatedSiteCoords)
    LUGA2_Core_Free(Crystal->SiteCoords);
  if (AllocatedSiteCoordsSpec)
    LUGA2_FreeMAC(&(Crystal->SiteCoordsSpec));
  if (AllocatedDirectLattice)
    LUGA2_Core_Free(Crystal->DirectLattice);
  if (AllocatedDirectLatticeSpec)
    LUGA2_FreeMAC(&(Crystal->DirectLatticeSpec));
  if (AllocatedCrystal)
    LUGA2_Core_Free(Crystal);
  return NULL;
}

size_t LUGA2_TBCrystalGetDimensionality(const LUGA2_TBCrystal *Crystal) {
  if (Crystal) {
    return Crystal->Dimensionality;
  }
  return 0;
}

size_t LUGA2_TBCrystalGetSiteCount(const LUGA2_TBCrystal *Crystal) {
  if (Crystal) {
    return Crystal->SiteCount;
  }
  return 0;
}

size_t LUGA2_TBCrystalGetBandCount(const LUGA2_TBCrystal *Crystal) {
  if (Crystal) {
    return Crystal->BandCount;
  }
  return 0;
}

bool LUGA2_TBCrystalSetDirectLatticeVal(LUGA2_TBCrystal *Crystal,
                                        const size_t     VectorId,
                                        const size_t     ComponentId,
                                        const double     Val) {
  size_t Index;

  if (Crystal) {
    if ((VectorId >= Crystal->Dimensionality) ||
        (ComponentId >= Crystal->Dimensionality)) {
      return false;
    }
    LUGA2_MACMultidimensionalToFlat(Crystal->DirectLatticeSpec, 2,
                                    (const size_t[]){ComponentId, VectorId},
                                    &Index);
    Crystal->DirectLattice[Index] = Val;
    return true;
  }
  return false;
}

bool LUGA2_TBCrystalGetDirectLatticeVal(const LUGA2_TBCrystal *Crystal,
                                        const size_t           VectorId,
                                        const size_t           ComponentId,
                                        double                *Val) {
  size_t Index;

  if (Crystal) {
    if (!Val) {
      return false;
    }
    if ((VectorId >= Crystal->Dimensionality) ||
        (ComponentId >= Crystal->Dimensionality)) {
      return false;
    }
    LUGA2_MACMultidimensionalToFlat(Crystal->DirectLatticeSpec, 2,
                                    (const size_t[]){ComponentId, VectorId},
                                    &Index);
    *Val = Crystal->DirectLattice[Index];
    return true;
  }
  return false;
}

bool LUGA2_TBCrystalSetSiteVal(LUGA2_TBCrystal *Crystal,
                               const size_t     SiteId,
                               const size_t     ComponentId,
                               const long int   Val) {
  size_t Index;

  if (Crystal) {
    if ((SiteId >= Crystal->SiteCount) ||
        (ComponentId >= Crystal->Dimensionality)) {
      return false;
    }
    LUGA2_MACMultidimensionalToFlat(Crystal->SiteCoordsSpec, 2,
                                    (const size_t[]){ComponentId, SiteId},
                                    &Index);
    Crystal->SiteCoords[Index] = Val;
    return true;
  }
  return false;
}

bool LUGA2_TBCrystalGetSiteVal(const LUGA2_TBCrystal *Crystal,
                               const size_t           SiteId,
                               const size_t           ComponentId,
                               long int              *Val) {
  size_t Index;

  if (Crystal) {
    if (!Val) {
      return false;
    }
    if ((SiteId >= Crystal->SiteCount) ||
        (ComponentId >= Crystal->Dimensionality)) {
      return false;
    }
    LUGA2_MACMultidimensionalToFlat(Crystal->SiteCoordsSpec, 2,
                                    (const size_t[]){ComponentId, SiteId},
                                    &Index);
    *Val = Crystal->SiteCoords[Index];
    return true;
  }
  return false;
}

bool LUGA2_TBCrystalSetTBHamiltonian(LUGA2_TBCrystal     *Crystal,
                                     const size_t         BandId1,
                                     const size_t         BandId2,
                                     const size_t         SiteId,
                                     const double complex Val) {
  size_t Index;

  if (Crystal) {
    if ((BandId1 >= Crystal->BandCount) || (BandId2 >= Crystal->BandCount) ||
        (SiteId >= Crystal->SiteCount)) {
      return false;
    }
    LUGA2_MACMultidimensionalToFlat(Crystal->HamiltonianSpec, 3,
                                    (const size_t[]){SiteId, BandId1, BandId2},
                                    &Index);
    Crystal->Hamiltonian[Index] = Val;
    return true;
  }
  return false;
}

bool LUGA2_TBCrystalGetTBHamiltonian(const LUGA2_TBCrystal *Crystal,
                                     const size_t           BandId1,
                                     const size_t           BandId2,
                                     const size_t           SiteId,
                                     double complex        *Val) {
  size_t Index;

  if (Crystal) {
    if (!Val) {
      return false;
    }
    if ((BandId1 >= Crystal->BandCount) || (BandId2 >= Crystal->BandCount) ||
        (SiteId >= Crystal->SiteCount)) {
      return false;
    }
    LUGA2_MACMultidimensionalToFlat(Crystal->HamiltonianSpec, 3,
                                    (const size_t[]){SiteId, BandId1, BandId2},
                                    &Index);
    *Val = Crystal->Hamiltonian[Index];
    return true;
  }
  return false;
}

bool LUGA2_TBCrystalSetTBPositionOperator(LUGA2_TBCrystal     *Crystal,
                                          const size_t         BandId1,
                                          const size_t         BandId2,
                                          const size_t         SiteId,
                                          const size_t         ComponentId,
                                          const double complex Val) {
  size_t Index;

  if (Crystal) {
    if ((BandId1 >= Crystal->BandCount) || (BandId2 >= Crystal->BandCount) ||
        (SiteId >= Crystal->SiteCount) ||
        (ComponentId >= Crystal->Dimensionality)) {
      return false;
    }
    LUGA2_MACMultidimensionalToFlat(
        Crystal->PositionOpSpec, 4,
        (const size_t[]){SiteId, BandId1, BandId2, ComponentId}, &Index);
    Crystal->PositionOp[Index] = Val;
    return true;
  }
  return false;
}

bool LUGA2_TBCrystalGetTBPositionOperator(const LUGA2_TBCrystal *Crystal,
                                          const size_t           BandId1,
                                          const size_t           BandId2,
                                          const size_t           SiteId,
                                          const size_t           ComponentId,
                                          double complex        *Val) {
  size_t Index;

  if (Crystal) {
    if (!Val) {
      return false;
    }
    if ((BandId1 >= Crystal->BandCount) || (BandId2 >= Crystal->BandCount) ||
        (SiteId >= Crystal->SiteCount) ||
        (ComponentId >= Crystal->Dimensionality)) {
      return false;
    }
    LUGA2_MACMultidimensionalToFlat(
        Crystal->PositionOpSpec, 4,
        (const size_t[]){SiteId, BandId1, BandId2, ComponentId}, &Index);
    *Val = Crystal->PositionOp[Index];
    return true;
  }
  return false;
}
